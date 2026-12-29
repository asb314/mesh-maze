# Jugar en red. Lo que no necesita conexión va aparte (lockstep), para poder probarlo con una red de mentira.
find_path(ENET_INCLUDE_DIR enet/enet.h REQUIRED)
if(MINGW)
	find_library(ENET_LIBRARY libenet.a REQUIRED) # dentro del exe: una DLL menos
else()
	find_library(ENET_LIBRARY enet REQUIRED)
endif()
add_part(mesh_maze_net
	lockstep.cpp
	connection.cpp
	datagram.cpp
	finder.cpp
	firewall.cpp
	network_test.cpp
	company.cpp
)
target_include_directories(mesh_maze_net PRIVATE ${ENET_INCLUDE_DIR})
target_link_libraries(mesh_maze_net PUBLIC mesh_maze_core PRIVATE ${ENET_LIBRARY})
if(WIN32)
	target_link_libraries(mesh_maze_net PRIVATE ws2_32 winmm iphlpapi ole32 oleaut32 uuid)
endif()
