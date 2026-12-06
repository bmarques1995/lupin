#pragma once

#ifdef LRENDERER_PLATFORM_WINDOWS
    #ifdef LRENDERER_EXPORTS
        #define LUPIN_API __declspec(dllexport)
    #elif defined(LRENDERER_EXPORTS)
        #define LUPIN_API __declspec(dllimport)
    #else
        #define LUPIN_API
    #endif
#else
    #define LUPIN_API
#endif
