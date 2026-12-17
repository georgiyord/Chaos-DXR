#ifndef YELLOW_RENDERER_H
#define YELLOW_RENDERER_H

#include <sal.h>
#ifdef YREND_EXPORTS
#define YREND_API __declspec(dllexport)
#else
#define YREND_API
#endif

extern "C"
{
    // Error result - return values for the API exposed functions.
    // 32 bit value
    //
    // |________|________|
    // 32       16       0
    //    HIGH      LOW
    //
    // the high 16 bits specify the ID of the logical grouping of errors
    // the low 16 bits specify the ID of the error in that particular group

    // YREND = Yellow Renderer, used as namespace
    // i just thought of the name and has 0 meaning

    enum YREND_ERR_RSLT : unsigned int
    {
        OK = 0x0,
        UNSPECIFIED = 0xFFFF,
    };

    struct FrameData
    {
        float cursorPos[2]; // NDC space
    };

    struct HWND__;
    typedef struct HWND__ *HWND;

    YREND_API enum YREND_ERR_RSLT YREND_changeResolution(unsigned int width, unsigned int height);
    YREND_API enum YREND_ERR_RSLT YREND_init(unsigned int width, unsigned int height, HWND windowHandle);
    YREND_API enum YREND_ERR_RSLT YREND_render();
    YREND_API void YREND_release();
    YREND_API unsigned long long YREND_getFrameIdx();
    YREND_API bool YREND_isInitialised();
    YREND_API enum YREND_ERR_RSLT YREND_loadCrtScene(const char *filename);
    YREND_API void YREND_TEMPORARY_moveCamera(const float direction[3], _Out_opt_ float newPosition[3]);
    YREND_API void YREND_TEMPORARY_setCameraPosition(float position[3]);
    YREND_API void YREND_TEMPORARY_setCameraOrientation(float yawAngle, float pitchAngle);
}

#endif