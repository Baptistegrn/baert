set(GAME_SOURCES
        src/main.cpp
)

if(ANDROID)
    add_library(ShadowWizardMoneyGangShowdown SHARED
            ${GAME_SOURCES}
    )

    set_target_properties(ShadowWizardMoneyGangShowdown PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}/out/${ANDROID_ABI}"
    )

    target_link_options(ShadowWizardMoneyGangShowdown PRIVATE
            -Wl,--export-dynamic
            -Wl,-u,JNI_OnLoad
            -Wl,-u,main # standard main
    )
else()
    add_executable(ShadowWizardMoneyGangShowdown
            ${GAME_SOURCES}
    )
endif()

if(EMSCRIPTEN)
    #default html by emcripten TODO :create html file for our game
    set_target_properties(ShadowWizardMoneyGangShowdown PROPERTIES SUFFIX ".html")
    target_link_options(ShadowWizardMoneyGangShowdown PRIVATE
            # uncomment this if our game use too much memory (very slow)
            #-sINITIAL_MEMORY=128MB
            #-sALLOW_MEMORY_GROWTH=1
    )
endif()

target_link_libraries(ShadowWizardMoneyGangShowdown PRIVATE
        BaertGame
)
