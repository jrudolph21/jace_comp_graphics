include_directories(${CMAKE_SOURCE_DIR}/src)

add_executable (glfwExample
  glfwExample.cpp 
  GLSL.cpp GLSL.h
)

add_executable(matrix_lab
    matrices_lab.cpp
    GLSL.cpp GLSL.h
    OpenGLCamera.h
)

add_executable(lamb_shader
    lamb_shader.cpp
    GLSL.cpp GLSL.h
    OpenGLCamera.h
)

add_executable(bp_shader
    bp_shader.cpp
    GLSL.cpp GLSL.h
    OpenGLCamera.h
)

add_executable(norm_shader
    normal_shader.cpp
    GLSL.cpp GLSL.h
    OpenGLCamera.h
)

add_executable(silverLevel
    silverLevelTest.cpp
    ISceneLoader.h
    SceneLoader.h 
    SceneParser_JSON.cpp 
    SceneParser_JSON.h    
    GLSL.cpp GLSL.h
    OpenGLCamera.h
    OpenGLTriangle.h    
)

add_executable(textureMapping 
    textureLab.cpp
    GLSL.cpp GLSL.h
    OpenGLCamera.h
    OpenGLTriangle.h    
)

add_executable(goldLevel
    test_goldLevel.cpp
    ISceneLoader.h
    SceneLoader.h 
    SceneParser_JSON.cpp 
    SceneParser_JSON.h    
    GLSL.cpp GLSL.h
    OpenGLCamera.h
    OpenGLTriangle.h    
)

target_link_libraries (glfwExample PRIVATE GLEW::GLEW)
target_link_libraries (glfwExample PRIVATE glfw)

if(APPLE)
    target_link_libraries(glfwExample PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(glfwExample PRIVATE OpenGL::GL)
endif()

target_link_libraries (glfwExample PRIVATE PNG::PNG)
target_link_libraries (glfwExample PRIVATE ZLIB::ZLIB)



target_link_libraries (matrix_lab PRIVATE GLEW::GLEW)
target_link_libraries (matrix_lab PRIVATE glfw)

if(APPLE)
    target_link_libraries(matrix_lab PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(matrix_lab PRIVATE OpenGL::GL)
endif()

target_link_libraries (matrix_lab PRIVATE PNG::PNG)
target_link_libraries (matrix_lab PRIVATE ZLIB::ZLIB)



target_link_libraries (lamb_shader PRIVATE GLEW::GLEW)
target_link_libraries (lamb_shader PRIVATE glfw)

if(APPLE)
    target_link_libraries(lamb_shader PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(lamb_shader PRIVATE OpenGL::GL)
endif()

target_link_libraries (lamb_shader PRIVATE PNG::PNG)
target_link_libraries (lamb_shader PRIVATE ZLIB::ZLIB)



target_link_libraries (bp_shader PRIVATE GLEW::GLEW)
target_link_libraries (bp_shader PRIVATE glfw)

if(APPLE)
    target_link_libraries(bp_shader PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(bp_shader PRIVATE OpenGL::GL)
endif()

target_link_libraries (bp_shader PRIVATE PNG::PNG)
target_link_libraries (bp_shader PRIVATE ZLIB::ZLIB)



target_link_libraries (norm_shader PRIVATE GLEW::GLEW)
target_link_libraries (norm_shader PRIVATE glfw)

if(APPLE)
    target_link_libraries(norm_shader PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(norm_shader PRIVATE OpenGL::GL)
endif()

target_link_libraries (norm_shader PRIVATE PNG::PNG)
target_link_libraries (norm_shader PRIVATE ZLIB::ZLIB)


target_link_libraries (silverLevel PRIVATE GLEW::GLEW)
target_link_libraries (silverLevel PRIVATE glfw)

if(APPLE)
    target_link_libraries(silverLevel PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(silverLevel PRIVATE OpenGL::GL)
endif()

target_link_libraries (silverLevel PRIVATE PNG::PNG)
target_link_libraries (silverLevel PRIVATE ZLIB::ZLIB)


target_link_libraries (textureMapping PRIVATE GLEW::GLEW)
target_link_libraries (textureMapping PRIVATE glfw)

if(APPLE)
    target_link_libraries(textureMapping PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(textureMapping PRIVATE OpenGL::GL)
endif()

target_link_libraries (textureMapping PRIVATE PNG::PNG)
target_link_libraries (textureMapping PRIVATE ZLIB::ZLIB)


target_link_libraries (goldLevel PRIVATE GLEW::GLEW)
target_link_libraries (goldLevel PRIVATE glfw)

if(APPLE)
    target_link_libraries(goldLevel PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(goldLevel PRIVATE OpenGL::GL)
endif()

target_link_libraries (goldLevel PRIVATE PNG::PNG)
target_link_libraries (goldLevel PRIVATE ZLIB::ZLIB)