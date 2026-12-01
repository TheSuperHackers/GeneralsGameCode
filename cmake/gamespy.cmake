set(GS_OPENSSL FALSE)
set(GAMESPY_SERVER_NAME "server.cnc-online.net")

FetchContent_Declare(
    gamespy
    GIT_REPOSITORY https://github.com/TheSuperHackers/GamespySDK.git
    GIT_TAG        b1b77d8f1f30d289b4b4910d305a377f706a0bf7
)

FetchContent_MakeAvailable(gamespy)
