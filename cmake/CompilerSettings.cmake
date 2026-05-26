# Compiler warnings
if(MSVC)
    add_compile_options(/W4 /sdl /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    add_compile_options(-Wshadow -Wnon-virtual-dtor -Wold-style-cast)
    add_compile_options(-Wcast-align -Wunused -Woverloaded-virtual)
    add_compile_options(-Wconversion -Wsign-conversion -Wnull-dereference)
    add_compile_options(-Wdouble-promotion -Wformat=2)
    add_compile_options(-Wimplicit-fallthrough)
endif()

# Sanitizers (debug only)
if(ENABLE_SANITIZERS AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# Optimization flags
if(NOT MSVC)
    add_compile_options(-O2 -g)
endif()

# Platform defines
if(APPLE)
    add_compile_definitions(__APPLE__)
elseif(UNIX)
    add_compile_definitions(__LINUX__)
endif()