/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 *  psputility_screenshot.h - Definitions and Functions for Screenshot section of the pspUtility library
 *
 * Copyright (c) 2026 ChaCheeChoo
 *
 */
#ifndef __PSPUTILITY_SCREENSHOT_H__
#define __PSPUTILITY_SCREENSHOT_H__

typedef enum
{
    /** Prompts user to save the screenshot */
    PSP_UTILITY_SCREENSHOT_PROMPT = 0,
    /** Automatically saves the screenshot */
    PSP_UTILITY_SCREENSHOT_AUTO,
    /** Prompts user and then displays a list of existing screenshots to overwrite */
    PSP_UTILITY_SCREENSHOT_PROMPT_LIST,
    /** Displays list of existing screenshots */
    PSP_UTILITY_SCREENSHOT_LIST
} SceUtilityScreenshotMode;

typedef enum
{
    PSP_UTILITY_SCREENSHOT_PNG = 1,
    PSP_UTILITY_SCREENSHOT_JPEG
} SceUtilityScreenshotExtension;

typedef struct SceUtilityScreenshotParam
{
    pspUtilityDialogCommon base;
    /** One of ::SceUtilityScreenshotMode */
    SceUtilityScreenshotMode mode;
    int unk_52;
    /** File extension. One of ::SceUtilityScreenshotExtension */
    SceUtilityScreenshotExtension fileExtension; 
    /** Unknown. Pass 100 */
    int unk_60; 
    /** Data obtained from sceDisplayGetFrameBuf() */
    void *framebufferPtr;
    int bufferWidth;
    int pixelFormat;
    /** Unknown. Pass 0 */
    int unk_76; 
    /** Unknown. Pass 0 */
    int unk_80; 
    /** Screen width (480) */
    int width;
    /** Screen height (272) */
    int height;
    /** Game's Title ID (for example UCJS10041) */
    char titleId[10];
    char reserved[2]; 
    /** Screenshot's filename */
    char filename[192];
    /** Set this to 1 to add _000X to filename */
    int autoIncrement; 
    /** Unknown. Ignore */
    int unk_300;
    /** Game name that will be displayed on folder */
    char gameName[128];
    /** PARENTAL_LEVEL value written to PSCM.DAT */
    int parentalLevel; 
    /** Unknown. Pass 0 */
    int unk_436; 
    /** Path to folder icon, 72x40 */
    char iconPath[64]; 
    /** Length of path */
    int iconPathLen;
    /** Size of image file */
    int iconSize;
    /** Path to folder background image, 480x272 */
    char picPath[64];
    /** Length of path */
    int picPathLen;
    /** Size of image file */
    int picSize;
    /** Unknown. Pass 1 */
    int unk_584; 

    /** Everything past this point can be left empty, PROMPT and AUTO will still work */
    /** Unknown. Pass 0xfa */
    int unk_588; 
    /** Unknown. Pass 100 */
    int unk_592; 
    /** Unknown. Pass 0xff5555e0 */
    unsigned int unk_596; 
    /** Unknown. Pass 5 */
    int unk_600;
    /** Unknown. Pass 1 */
    int unk_604; 
    /** Unknown. Pass 1 */
    int unk_608; 
    /** Unknown. Pass 0x14 */
    int unk_612; 
    /** Unknown. Pass 0x14 */
    int unk_616; 
    /** Unknown. Pass 0x14 */
    int unk_620; 
    /** Unknown. Pass 0x14 */
    int unk_624; 
    /** Unknown. Pass 0xf */
    int unk_628; 
    /** Unknown. Pass 0xf */
    int unk_632; 
    /** Unknown. Pass 0x14 */
    int unk_636; 
    /** Unknown. Pass 0x14 */
    int unk_640; 
    /** Unknown. Pass 0xffffffff */
    unsigned int unk_644; 
    /** Unknown. Pass 1 */
    int unk_648; 
    /** Unknown. Pass 0x8080803f */
    unsigned int unk_652; 
    /** Unknown. Pass 2 */
    int unk_656; 
    /** Unknown. Pass 3 */
    int unk_660; 
    /** Unknown. Pass 2 */
    int unk_664; 
    /* Looks like another path */
    char unkPath[256]; 
    /** unkPath length */
    int unkPathLen;
} SceUtilityScreenshotParam;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Init the Screenshot Utility Dialog
 *
 * @param params - Screenshot parameters.
 *
 * @return < 0 on error.
 */
int sceUtilityScreenshotInitStart(SceUtilityScreenshotParam *params);

/**
 * Shutdown the Screenshot Utility Dialog. After calling this function you must
 *
 * poll sceUtilityScreenshotUpdate() until it returns PSP_UTILITY_DIALOG_NONE.
 *
 * @return < 0 on error.
 */
int sceUtilityScreenshotShutdownStart(void);

/**
 * Refresh the GUI for the Screenshot Utility Dialog
 *
 * @param n - Unknown, pass 1.
 *
 * @return < 0 on error.
 */
int sceUtilityScreenshotUpdate(int n);

/**
 * Get the status of running Screenshot Utility Dialog
 *
 * @return the current status. See ::pspUtilityDialogState for details.
 */
int sceUtilityScreenshotGetStatus(void);

/**
 * Unknown
 */
int sceUtilityScreenshotContStart(void);

#ifdef __cplusplus
}
#endif

#endif