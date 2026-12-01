set(GS_OPENSSL FALSE)
set(GAMESPY_SERVER_NAME "server.cnc-online.net")

FetchContent_Declare(
    gamespy
    GIT_REPOSITORY https://github.com/TheSuperHackers/GamespySDK.git
    GIT_TAG        b1b77d8f1f30d289b4b4910d305a377f706a0bf7
)

FetchContent_MakeAvailable(gamespy)

# The game code includes winsock.h through windows.h, so the GameSpy headers must not include winsock2.h.
get_target_property(GAMESPY_INTERFACE_DEFINITIONS gamespy INTERFACE_COMPILE_DEFINITIONS)
if(GAMESPY_INTERFACE_DEFINITIONS)
    list(REMOVE_ITEM GAMESPY_INTERFACE_DEFINITIONS GSI_WINSOCK2)
    set_target_properties(gamespy PROPERTIES INTERFACE_COMPILE_DEFINITIONS "${GAMESPY_INTERFACE_DEFINITIONS}")
endif()
