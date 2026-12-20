-- include subprojects
includes("lib/commonlibsse-ng")

-- set project constants
set_project("DontSellIt")
set_version("1.1.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")

-- add common rules
add_rules("mode.debug", "mode.releasedbg")
set_defaultmode("releasedbg")
add_rules("plugin.vsxmake.autoupdate")

-- define targets
target("DontSellIt")
    add_rules("commonlibsse-ng.plugin", {
        name = "DontSellIt",
        author = "BocuseBaguette",
        description = "Prevents favorite items from being sold or consumed by crafting"
    })

    -- add src files
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")
