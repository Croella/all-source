require("tools/premakexbox/xbox360")

dependencies = {
	basePath = "./deps"
}

function dependencies.load()
	dir = path.join(dependencies.basePath, "premake/*.lua")
	deps = os.matchfiles(dir)

	for i, dep in pairs(deps) do
		dep = dep:gsub(".lua", "")
		require(dep)
	end
end

function dependencies.imports()
	for i, proj in pairs(dependencies) do
		if type(i) == 'number' then
			proj.import()
		end
	end
end

function dependencies.projects()
	for i, proj in pairs(dependencies) do
		if type(i) == 'number' then
			proj.project()
		end
	end
end


workspace "ElusiveEngine"
    configurations { "Release" }
	system "xbox360"
    location "build"
    characterset "MBCS"
    staticruntime "On"

solution "ElusiveEngine"

local xdk = os.getenv("XEDK") or "C:/Program Files (x86)/Microsoft Xbox 360 SDK"
dependencies.load()

project "Elusive"
    kind "SharedLib"
    language "C++"
    
	configfile "c:/xex.xml"

    files {
        "src/**.h",
        "src/**.cpp"
    }
    
    includedirs {
        "src",
        "src/components",
        "common",
        "security",
    }
    
    libdirs {
        xdk .. "/lib/xbox",
        "build/%{cfg.buildcfg}",
    }
    dependencies.imports()
    
    links {
        "xboxkrnl.lib",
        "xnet.lib",
        "xhttp.lib",
        "xapilib.lib"
    }

    linkoptions {
        "/dll",
        "/ignore:4089",
        "/ALIGN:128,4096"
    }
    
    defines {
        "_XBOX",
        "LTCG",
        "_LIB"
    }

    dependson { "xexutils", "ElusiveCommon", "ElusiveSecurity" }
    
    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"
        symbols "Off"
        flags { "LinkTimeOptimization" }
        objdir "build/obj"
        linkoptions { "/LTCG" }
        links { "xexutils.lib", "ElusiveCommon.lib", "ElusiveSecurity.lib" }
        targetname "Elusive"
        targetextension ".xex"
        targetdir "build/Release"
        xexoutput "Elusive.xex"

    filter {}

project "ElusiveCommon"
    kind "StaticLib"
    language "C++"

    files {
        "common/**.h",
        "common/**.cpp"
    }
    
    includedirs {
        "common",
        "src",
    }
    
    libdirs {
        xdk .. "/lib/xbox",
        "build/%{cfg.buildcfg}",
    }

    linkoptions {
        "/ignore:4089",
    }
    
    dependencies.imports()
    
    links {
        "xboxkrnl.lib",
        "xnet.lib",
        "xhttp.lib",
        "xapilib.lib"
    }
    
    defines {
        "_XBOX",
        "_LIB"
    }

    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"
        symbols "Off"
        flags { "LinkTimeOptimization" }
        objdir "build/obj"
        linkoptions { "/LTCG" }
        links { "xexutils.lib" }
        links { "xexutils.lib" }
        targetname "ElusiveCommon"
        targetextension ".lib"
        targetdir "build/Release"

    filter {}


project "ElusiveSecurity"
    kind "StaticLib"
    language "C++"

    files {
        "security/**.h",
        "security/**.cpp"
    }
    
    includedirs {
        "security",
        "common",
        "src",
    }
    
    libdirs {
        xdk .. "/lib/xbox",
        "build/%{cfg.buildcfg}",
    }

    linkoptions {
        "/ignore:4089",
    }
    
    dependencies.imports()
    
    links {
        "xboxkrnl.lib",
        "xnet.lib",
        "xhttp.lib",
        "xapilib.lib"
    }
    
    defines {
        "_XBOX",
        "_LIB"
    }

    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"
        symbols "Off"
        flags { "LinkTimeOptimization" }
        objdir "build/obj"
        linkoptions { "/LTCG" }
        links { "xexutils.lib" }
        links { "xexutils.lib" }
        targetname "ElusiveSecurity"
        targetextension ".lib"
        targetdir "build/Release"

    filter {}

group "Dependencies"
    dependencies.projects()