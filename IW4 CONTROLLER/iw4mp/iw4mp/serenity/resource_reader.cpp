#include <pch.h>

std::map<int, ResourceReader::ResInfo_t> ResourceReader::LoadedResources;
HMODULE ResourceReader::CurrentModule = nullptr;

void* ResourceReader::LoadResource(const int res_id, size_t* const outSize)
{
	if (!CurrentModule)
	{
		return nullptr;
	}

	if (const auto it = LoadedResources.find(res_id); it != LoadedResources.end())
	{
		if (outSize)
		{
			*outSize = it->second.size;
		}
		return it->second.resource_pointer;
	}

	const auto res = FindResourceA(CurrentModule, MAKEINTRESOURCEA(res_id), "BINARY");
	if (!res)
	{
		return nullptr;
	}

	const auto loaded = ::LoadResource(CurrentModule, res);
	if (!loaded)
	{
		return nullptr;
	}

	auto* const pointer = LockResource(loaded);
	const auto size = SizeofResource(CurrentModule, res);
	LoadedResources[res_id] = { pointer, size };
	if (outSize)
	{
		*outSize = size;
	}
	return pointer;
}

ResourceReader::ResourceReader(const int res_id)
{
	ResourcePointer = static_cast<unsigned char*>(LoadResource(res_id, &Size));
}

ResourceReader::~ResourceReader() = default;

size_t ResourceReader::Read(void* const buffer, const size_t size)
{
	auto sizeToRead = size;
	if (Index + size > Size)
	{
		sizeToRead = Size - Index;
	}

	memcpy(buffer, &ResourcePointer[Index], sizeToRead);
	Index += sizeToRead;
	return sizeToRead;
}

size_t ResourceReader::GetSize() const
{
	return Size;
}

void ResourceReader::Seek(const long offset, const int origin)
{
	switch (origin)
	{
	case SEEK_SET:
		Index = offset;
		break;
	case SEEK_CUR:
		Index += offset;
		break;
	case SEEK_END:
		Index = Size + offset;
		break;
	default:
		break;
	}
}

long ResourceReader::Tell() const
{
	return static_cast<long>(Index);
}
