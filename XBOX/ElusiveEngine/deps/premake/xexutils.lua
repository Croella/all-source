xexutils = {
	source = path.join(dependencies.basePath, "xexutils"),
}

function xexutils.import()
	links { "xexutils" }
	xexutils.includes()
end

function xexutils.includes()
	includedirs {
		path.join(xexutils.source, "include"),
	}
end

function xexutils.project()
	project "xexutils"
		language "C++"

		xexutils.includes()

        libdirs {
		    path.join(xexutils.source, "lib"),
        }
        
		files {
			path.join(xexutils.source, "src/**.h"),
			path.join(xexutils.source, "src/**.cpp"),
		}
        
		warnings "Off"
		kind "StaticLib"
        
        defines { "_XBOX" }
        
        filter "configurations:Release"
            defines { "NDEBUG" }
            optimize "Speed"
            symbols "Off"
            flags { "LinkTimeOptimization" }
            targetname "xexutils"
            targetdir "build/Release"
            objdir "build/obj/Release"
end

table.insert(dependencies, xexutils)