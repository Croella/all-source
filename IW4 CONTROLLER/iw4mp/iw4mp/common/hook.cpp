#include <pch.h>
#include <cstdlib> // strtoul, for find_pattern's own hex-byte parsing below

namespace
{
	// Splits an IDA-style pattern ("48 8B ?? 89 5C 24 08") into raw bytes
	// plus a parallel wildcard mask. Accepts both '?' and '??' for a
	// wildcard byte -- both conventions show up depending on which tool
	// generated the pattern, and treating a single '?' as "skip to the
	// next space" already covers '??' too (the second '?' is just more of
	// the same token).
	void parse_pattern(const char* pattern, std::vector<std::uint8_t>& bytes, std::vector<bool>& wildcard)
	{
		for (const char* p = pattern; *p;)
		{
			while (*p == ' ') ++p;
			if (!*p) break;

			if (*p == '?')
			{
				bytes.push_back(0);
				wildcard.push_back(true);
				while (*p == '?') ++p;
			}
			else
			{
				bytes.push_back(static_cast<std::uint8_t>(std::strtoul(p, nullptr, 16)));
				wildcard.push_back(false);
				while (*p && *p != ' ') ++p;
			}
		}
	}
}

void* utils::hook::find_pattern(const char* pattern, void* start, size_t length)
{
	if (!start)
	{
		const auto base = reinterpret_cast<std::uint8_t*>(GetModuleHandle(nullptr));
		if (!base)
		{
			return nullptr;
		}

		// Real SizeOfImage from the PE header rather than a guessed range
		// (the old free-function `signature` class above defaults to a
		// hard-coded 0x800000 from 0x400000, which assumes a specific
		// base/size that doesn't hold for this x64 target at all).
		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);

		start = base;
		length = nt->OptionalHeader.SizeOfImage;
	}

	std::vector<std::uint8_t> bytes;
	std::vector<bool> wildcard;
	parse_pattern(pattern, bytes, wildcard);

	if (bytes.empty() || bytes.size() > length)
	{
		return nullptr;
	}

	const auto* data = static_cast<const std::uint8_t*>(start);
	for (size_t i = 0; i <= length - bytes.size(); ++i)
	{
		size_t j = 0;
		for (; j < bytes.size(); ++j)
		{
			if (!wildcard[j] && data[i + j] != bytes[j])
			{
				break;
			}
		}

		if (j == bytes.size())
		{
			return const_cast<std::uint8_t*>(data + i);
		}
	}

	return nullptr;
}

// See hook.h for the disp_offset/insn_end_offset contract. Reads the
// 4-byte little-endian displacement embedded at match+disp_offset and
// adds it to match+insn_end_offset -- exactly how the CPU itself
// computes a RIP-relative operand's effective address at runtime.
void* utils::hook::find_pattern_rip(const char* pattern, size_t disp_offset, size_t insn_end_offset, void* start, size_t length)
{
	const auto match = static_cast<std::uint8_t*>(find_pattern(pattern, start, length));
	if (!match)
	{
		return nullptr;
	}

	const auto disp = *reinterpret_cast<const std::int32_t*>(match + disp_offset);
	return match + insn_end_offset + disp;
}


void utils::hook::signature::process()
{
	if (this->signatures_.empty()) return;

	const auto start = static_cast<char*>(this->start_);

	const unsigned int sig_count = this->signatures_.size();
	const auto containers = this->signatures_.data();

	for (size_t i = 0; i < this->length_; ++i)
	{
		const auto address = start + i;

		for (unsigned int k = 0; k < sig_count; ++k)
		{
			const auto container = &containers[k];

			unsigned int j;
			for (j = 0; j < static_cast<unsigned int>(container->mask.size()); ++j)
			{
				if (container->mask[j] != '?' && container->signature[j] != address[j])
				{
					break;
				}
			}

			if (j == container->mask.size())
			{
				container->callback(address);
			}
		}
	}
}

void utils::hook::signature::add(const container& container)
{
	signatures_.push_back(container);
}

bool utils::hook::is_relatively_far(const void* pointer, const void* data, int offset)
{
	const int64_t diff = size_t(data) - (size_t(pointer) + offset);
	const auto small_diff = int32_t(diff);
	return diff != int64_t(small_diff);
}

void utils::hook::call(void* pointer, void* data)
{
	if (is_relatively_far(pointer, data))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	auto* patch_pointer = PBYTE(pointer);
	utils::hook::set<uint8_t>(patch_pointer, 0xE8);
	utils::hook::set<int32_t>(patch_pointer + 1, int32_t(size_t(data) - (size_t(pointer) + 5)));
}

void utils::hook::call(const size_t pointer, void* data)
{
	return utils::hook::call(reinterpret_cast<void*>(pointer), data);
}

void utils::hook::call(const size_t pointer, const size_t data)
{
	return utils::hook::call(pointer, reinterpret_cast<void*>(data));
}

namespace
{
	// Original bytes captured per patched address, so utils::hook::restore()
	// can undo a set()/nop() later. Keyed by address rather than owned by a
	// handle/object since callers currently patch via bare free functions
	// (unlike call_hook, which is scoped/RAII) -- this gives the same
	// restore capability without changing every call site to hold an object.
	std::unordered_map<std::uintptr_t, std::vector<std::uint8_t>> g_original_bytes;

	void save_original_if_absent(std::uintptr_t address, const void* place, size_t size)
	{
		if (g_original_bytes.contains(address)) return;

		std::vector<std::uint8_t> original(size);
		memcpy(original.data(), place, size);
		g_original_bytes.emplace(address, std::move(original));
	}

	void write_bytes(void* place, const void* buffer, size_t size)
	{
		DWORD oldProtect = 0;
		VirtualProtect(place, size, PAGE_EXECUTE_READWRITE, &oldProtect);
		memcpy(place, buffer, size);
		VirtualProtect(place, size, oldProtect, &oldProtect);
		FlushInstructionCache(GetCurrentProcess(), place, size);
	}
}

void utils::hook::set(std::uintptr_t address, std::vector<std::uint8_t>&& bytes)
{
	auto* place = reinterpret_cast<void*>(address);
	save_original_if_absent(address, place, bytes.size());
	write_bytes(place, bytes.data(), bytes.size());
}

void utils::hook::set(std::uintptr_t address, void* buffer, size_t size)
{
	auto* place = reinterpret_cast<void*>(address);
	save_original_if_absent(address, place, size);
	write_bytes(place, buffer, size);
}

void utils::hook::restore(std::uintptr_t address)
{
	const auto it = g_original_bytes.find(address);
	if (it == g_original_bytes.end()) return;

	write_bytes(reinterpret_cast<void*>(address), it->second.data(), it->second.size());
	g_original_bytes.erase(it);
}

void utils::hook::nop(std::uintptr_t place, std::size_t number)
{
	set(place, std::vector<std::uint8_t>(number, 0x90));
}

void utils::hook::jump(std::uintptr_t address, void* destination)
{
	if (!address) return;

	std::uint8_t* bytes = new std::uint8_t[5];
	*bytes = 0xE9;
	*reinterpret_cast<std::uint32_t*>(bytes + 1) = CalculateRelativeJMPAddress(address, destination);

	utils::hook::set(address, bytes, 5);

	delete[] bytes;
}

utils::hook::call_hook& utils::hook::call_hook::operator=(call_hook&& other) noexcept
{
	if (this != &other)
	{
		restore();
		pointer_ = other.pointer_;
		original_ = other.original_;
		other.pointer_ = nullptr;
	}
	return *this;
}

void utils::hook::call_hook::set(void* pointer, void* destination)
{
	restore();

	pointer_ = pointer;
	memcpy(original_.data(), pointer_, original_.size());

	utils::hook::call(pointer_, destination);
}

void utils::hook::call_hook::restore()
{
	if (!pointer_) return;

	utils::hook::set(reinterpret_cast<std::uintptr_t>(pointer_), original_.data(), original_.size());
	pointer_ = nullptr;
}