add_library(shader STATIC Shader.cpp)
target_include_directories(shader PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_libraries(shader PUBLIC glad)

add_library(camera STATIC Camera.cpp)
target_include_directories(camera PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

add_library(mesh STATIC Mesh.cpp)
target_include_directories(mesh PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_directories(mesh PUBLIC
	${OUTSIDEOPENGLLIB}
)

target_link_libraries(mesh PUBLIC 
	glad
	shader
	assimp
)

add_library(model STATIC Model.cpp)
target_include_directories(model PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_libraries(model PUBLIC 
	glad
	stb_image
	mesh
	shader
	assimp
)

add_library(textrender STATIC TextRender.cpp)
target_include_directories(textrender PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_libraries(textrender PUBLIC
	glad
	freetype
	shader
)

add_library(exrloader STATIC EXRLoader.cpp)
target_include_directories(exrloader PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_libraries(exrloader PUBLIC
	glad
	OpenEXR::OpenEXR
)

add_library(monitor STATIC Monitor.cpp)
target_include_directories(monitor PUBLIC
	${HEADPATH}
	${OUTSIDEOPENGLHEAD}
)

target_link_libraries(monitor PUBLIC glad)

add_executable (app main.cpp glad_compute.cpp)

set_target_properties(app PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY ${BINPATH}
)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET app PROPERTY CXX_STANDARD 20)
endif()

