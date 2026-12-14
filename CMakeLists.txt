cmake_minimum_required (VERSION 3.20)

project (pbr VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

set(OUTSIDEOPENGLHEAD "C:/cs/OpenGL/include" CACHE PATH
    "Directory containing OpenGL-related third-party headers")
set(OUTSIDEOPENGLLIB "C:/cs/OpenGL/lib" CACHE PATH
    "Directory containing OpenGL-related third-party libraries")

set(BINPATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(HEADPATH ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(LIBPATH ${CMAKE_CURRENT_SOURCE_DIR}/lib)
set(SRCPATH ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(glad STATIC ${SRCPATH}/glad.c)

target_include_directories(glad PUBLIC ${OUTSIDEOPENGLHEAD})

add_library(stb_image STATIC ${SRCPATH}/stb_image.cpp)

target_include_directories(stb_image PUBLIC ${OUTSIDEOPENGLHEAD})

add_library(assimp SHARED IMPORTED GLOBAL)

set_target_properties(assimp PROPERTIES
    IMPORTED_IMPLIB
        ${OUTSIDEOPENGLLIB}/assimp-vc143-mtd.lib
    IMPORTED_LOCATION
        ${OUTSIDEOPENGLLIB}/assimp-vc143-mtd.dll
    INTERFACE_INCLUDE_DIRECTORIES
        ${OUTSIDEOPENGLHEAD}
)

set(Imath_DIR "C:/cs/OpenGL/openexr/install/lib/cmake/Imath" CACHE PATH
    "CMake package directory for Imath")

set(OPENEXR_ROOT "C:/cs/OpenGL/openexr/install" CACHE PATH
    "OpenEXR installation prefix")

find_package(Imath CONFIG REQUIRED)

find_package(OpenEXR CONFIG REQUIRED
    PATHS ${OPENEXR_ROOT}
    NO_DEFAULT_PATH
)

add_subdirectory (src)

set_target_properties(glad stb_image shader camera mesh model textrender exrloader monitor
    PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBPATH}
)

target_include_directories(app PRIVATE
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_directories(app PRIVATE 
	${OUTSIDEOPENGLLIB} 
)

target_link_libraries(app PRIVATE 
	glad
	stb_image
	opengl32
	glfw3
	freetype
	shader
	camera
	model
	textrender
	exrloader
	monitor
)
