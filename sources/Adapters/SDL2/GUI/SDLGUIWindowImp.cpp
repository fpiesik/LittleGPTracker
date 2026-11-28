#include "SDLGUIWindowImp.h"
#include "Application/Model/Config.h"
#include "Application/Model/Song.h"
#include "Application/Utils/char.h"
#include "System/Console/Trace.h"
#include "System/Console/n_assert.h"
#include "System/System/System.h"
#include "UIFramework/BasicDatas/FontConfig.h"
#include "UIFramework/BasicDatas/GUIEvent.h"
#include "UIFramework/SimpleBaseClasses/GUIWindow.h"
#include <assert.h>
#include <string.h>

SDLGUIWindowImp *instance_;

unsigned short appWidth = 480;
unsigned short appHeight = 242;
static const int windowHeight = 270;

SDLGUIWindowImp::SDLGUIWindowImp(GUICreateWindowParams &p) {

    SDLCreateWindowParams &sdlP = (SDLCreateWindowParams &)p;
    cacheFonts_ = sdlP.cacheFonts_;
    framebuffer_ = sdlP.framebuffer_;

    // By default if we are not running a framebuffer device
    // we assumed it's windowed

    windowed_ = !framebuffer_;

    SDL_DisplayMode displayMode;

    // SDL Prioritises screens so just take the first for now.

    int displayModeRet = SDL_GetDesktopDisplayMode(0, &displayMode);

    if (displayModeRet < 0) {
        Trace::Error("DISPLAY", "No display mode found.  Error Code: %d.",
                     displayModeRet);
    }

    NAssert(displayModeRet >= 0);

#if defined(PLATFORM_PSP)
    int screenWidth = 480;
    int screenHeight = 272;
    windowed_ = false;
#elif defined(RS97)
    int screenWidth = 320;
    int screenHeight = 240;
    windowed_ = false;
#else
    int screenWidth = displayMode.w;
    int screenHeight = displayMode.h;
#endif

#if defined(RS97)
    /* Pick the best bitdepth for the RS97 as it will select 32 as its default,
     * even though that's slow */
    bitDepth_ = 16;
#else
    bitDepth_ = SDL_BITSPERPIXEL(displayMode.format);
#endif

    const char *driverName = SDL_GetVideoDriver(0);

    Trace::Log("DISPLAY", "Using driver %s. Screen (%d,%d) Bpp:%d", driverName,
               screenWidth, screenHeight, bitDepth_);

    // SDL2 uses the current twelve-track layout exclusively. The former
    // 320x240 desktop layout no longer matches the enlarged views.
    appWidth = 480;
    // The 30 eight-pixel rows end with the track indicators and navigator.
    appHeight = 242;
    renderArea_.x = renderArea_.y = 0;
    renderArea_.w = appWidth;
    renderArea_.h = appHeight;

    bool fullscreen = false;

    const char *fullscreenValue = Config::GetInstance()->GetValue("FULLSCREEN");
    if ((fullscreenValue) && (!strcmp(fullscreenValue, "YES"))) {
        fullscreen = true;
    }

    if (!strcmp(driverName, "fbcon")) {
        framebuffer_ = true;
        windowed_ = false;
    }

#ifdef PLATFORM_PSP
    mult_ = 1;
#else
    int multFromSize = MIN(screenHeight / windowHeight, screenWidth / appWidth);
    const char *mult = Config::GetInstance()->GetValue("SCREENMULT");
    if (mult) {
        mult_ = atoi(mult);
    } else {
        if (framebuffer_) {
            mult_ = multFromSize;
        } else {
            mult_ = 1;
        }
    }
#endif
    // Keep square pixels and fit the canvas inside the native desktop.
    if (fullscreen) {
        mult_ = MIN(mult_,
                    MIN(screenWidth / appWidth, screenHeight / windowHeight));
    }
    if (mult_ < 1) {
        mult_ = 1;
    }
    // Create a window that is the requested size

    screenRect_._topLeft._x = 0;
    screenRect_._topLeft._y = 0;
    // SDL restores the creation size when leaving desktop fullscreen.
    screenRect_._bottomRight._x = windowed_ ? appWidth : screenWidth;
    screenRect_._bottomRight._y = windowed_ ? windowHeight : screenHeight;

    Trace::Log("DISPLAY", "Creating SDL Window (%d,%d)", screenRect_.Width(),
               screenRect_.Height());
    window_ = SDL_CreateWindow(
        "LittleGPTracker", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        screenRect_.Width(), screenRect_.Height(),
        fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_SHOWN);
    NAssert(window_);

    // Compute the x & y offset to locate our app window

    appAnchorX_ = (screenRect_.Width() - appWidth * mult_) / 2;
    appAnchorY_ = screenRect_.Height() - appHeight * mult_;

    SDL_SetWindowIcon(window_, SDL_LoadBMP("lgpt_icon.bmp"));
    surface_ = SDL_GetWindowSurface(window_);

    NAssert(surface_);
    // Keep a logical canvas in desktop builds so switching between windowed
    // and fullscreen never requires replacing the drawing surface.
    scaleToHeight_ = true;
    if (scaleToHeight_) {
        // Scale the complete logical surface, including pixel overlays.
        surface_ = SDL_CreateRGBSurfaceWithFormat(0, appWidth, appHeight, 32,
                                                  SDL_PIXELFORMAT_ARGB8888);
        NAssert(surface_);
        mult_ = 1;
        appAnchorX_ = appAnchorY_ = 0;
        screenRect_ = GUIRect(0, 0, appWidth, appHeight);
    }

    Uint32 rmask, gmask, bmask, amask;

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    rmask = 0xff000000;
    gmask = 0x00ff0000;
    bmask = 0x0000ff00;
    amask = 0x000000ff;
#else
    rmask = 0x000000ff;
    gmask = 0x0000ff00;
    bmask = 0x00ff0000;
    amask = 0xff000000;
#endif

    instance_ = this;
    currentColor_ = 0;
    backgroundColor_ = 0;
    foregroundColor_ = 0;
    SDL_ShowCursor(SDL_DISABLE);
    FontConfig();

    if (cacheFonts_) {
        Trace::Log("DISPLAY", "Preparing fonts");
        prepareFonts();
    }
    updateCount_ = 0;
};

SDLGUIWindowImp::~SDLGUIWindowImp() {
    if (scaleToHeight_)
        SDL_FreeSurface(surface_);
}

static SDL_Surface *fonts[FONT_COUNT];

void SDLGUIWindowImp::prepareFullFonts() {
    Trace::Log("DISPLAY", "Preparing full font cache");
    Uint32 rmask, gmask, bmask, amask;

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    rmask = 0xff000000;
    gmask = 0x00ff0000;
    bmask = 0x0000ff00;
    amask = 0x000000ff;
#else
    rmask = 0x000000ff;
    gmask = 0x0000ff00;
    bmask = 0x00ff0000;
    amask = 0xff000000;
#endif

    for (int i = 0; i < FONT_COUNT; i++) {

        if (fonts[i] == NULL) {
            fonts[i] = SDL_CreateRGBSurface(
                SDL_SWSURFACE, 8 * mult_, 8 * mult_,
                surface_->format->BitsPerPixel, surface_->format->Rmask,
                surface_->format->Gmask, surface_->format->Bmask,
                surface_->format->Amask);
        }
        if (fonts[i] == NULL) {
            Trace::Error("[DISPLAY] Failed to create font surface %d", i);
        } else {
            SDL_LockSurface(fonts[i]);
            int pixelSize = fonts[i]->format->BytesPerPixel;
            unsigned char *bgPtr = (unsigned char *)&backgroundColor_;
            unsigned char *fgPtr = (unsigned char *)&foregroundColor_;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
            bgPtr += (4 - pixelSize);
            fgPtr += (4 - pixelSize);
#endif
            const unsigned char *src = font + i * 8;
            unsigned char *dest = (unsigned char *)fonts[i]->pixels;
            for (int y = 0; y < 8; y++) {
                for (int n = 0; n < mult_; n++) {
                    for (int x = 0; x < 8; x++) {
                        unsigned char *pxlPtr = src[x] ? bgPtr : fgPtr;
                        for (int m = 0; m < mult_; m++) {
                            memcpy(dest, pxlPtr, pixelSize);
                            dest += pixelSize;
                        }
                    }
                    dest += fonts[i]->pitch - 8 * pixelSize * mult_;
                }
                if (y < 7)
                    src += FONT_WIDTH;
            }
            SDL_UnlockSurface(fonts[i]);
        };
    };
}

void SDLGUIWindowImp::prepareFonts() {

    Trace::Log("DISPLAY", "Preparing font cache");
    Config *config = Config::GetInstance();

    unsigned char r, g, b;
    const char *value = config->GetValue("BACKGROUND");
    if (value) {
        char2hex(value, &r);
        char2hex(value + 2, &g);
        char2hex(value + 4, &b);
    } else {
        r = 0xF1;
        g = 0xF1;
        b = 0x96;
    }
    backgroundColor_ = SDL_MapRGB(surface_->format, r, g, b);

    value = config->GetValue("FOREGROUND");
    if (value) {
        char2hex(value, &r);
        char2hex(value + 2, &g);
        char2hex(value + 4, &b);
    } else {
        r = 0x77;
        g = 0x6B;
        b = 0x56;
    }
    foregroundColor_ = SDL_MapRGB(surface_->format, r, g, b);

    prepareFullFonts();
}

void SDLGUIWindowImp::DrawChar(const char c, GUIPoint &pos,
                               GUITextProperties &p) {
    int xx, yy;
    transform(pos, &xx, &yy);

    if ((xx < 0) || (yy < 0))
        return;
    if ((xx >= screenRect_._bottomRight._x) ||
        (yy >= screenRect_._bottomRight._y))
        return;
    if ((!framebuffer_ || scaleToHeight_) && updateCount_ < MAX_OVERLAYS) {
        SDL_Rect *area = updateRects_ + updateCount_++;
        area->x = xx;
        area->y = yy - (p.extendBackgroundTop1_ ? 1 : 0);
        area->h = 8 * mult_ + (p.extendBackgroundTop1_ ? 1 : 0);
        area->w = 8 * mult_;
    }

    if (p.extendBackgroundTop1_ && yy > 0) {
        SDL_Rect extension = {xx, yy - 1, 8 * mult_, 1};
        SDL_FillRect(surface_, &extension, currentColor_);
    }

    bool useCache = false;
    if (cacheFonts_ && (currentColor_ == foregroundColor_) && (!p.invert_)) {
        useCache = true;
    }

    if (useCache) {

        SDL_Rect srcRect;
        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.w = 8 * mult_;
        srcRect.h = 8 * mult_;

        SDL_Rect dstRect;
        dstRect.x = xx;
        dstRect.y = yy;
        dstRect.w = 8 * mult_;
        dstRect.h = 8 * mult_;

        unsigned int fontID = c;
        if (fontID < FONT_COUNT) {
            SDL_BlitSurface(fonts[fontID], &srcRect, surface_, &dstRect);
        }

    } else {
        // prepare bg & fg pixel ptr
        int pixelSize = surface_->format->BytesPerPixel;
        unsigned char *bgPtr = (unsigned char *)&backgroundColor_;
        unsigned char *fgPtr = (unsigned char *)&currentColor_;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
        bgPtr += (4 - pixelSize);
        fgPtr += (4 - pixelSize);
#endif
        const unsigned char *src = font + c * 8;
        unsigned char *dest = ((unsigned char *)surface_->pixels) +
                              (yy * surface_->pitch) + xx * pixelSize;

        for (int y = 0; y < 8; y++) {
            for (int n = 0; n < mult_; n++) {
                for (int x = 0; x < 8; x++) {
                    const int shift =
                        p.indicatorEdge_ ==
                                GUITextProperties::INDICATOR_EDGE_LEFT
                            ? -1
                            : (p.indicatorEdge_ ==
                                       GUITextProperties::
                                           INDICATOR_EDGE_RIGHT_SHIFT_LEFT
                                   ? 1
                                   : 0);
                    const int sourceX = x + shift;
                    const bool sourcePixel =
                        sourceX >= 0 && sourceX < 8 ? src[sourceX] : true;
                    unsigned char *pxlPtr =
                        (sourcePixel ^ (unsigned char)p.invert_) ? bgPtr
                                                                 : fgPtr;
                    ;
                    for (int m = 0; m < mult_; m++) {
                        memcpy(dest, pxlPtr, pixelSize);
                        dest += pixelSize;
                    }
                }
                dest += surface_->pitch - 8 * pixelSize * mult_;
            }
            if (y < 7)
                src += FONT_WIDTH;
        }
    }
}

void SDLGUIWindowImp::transform(const GUIRect &srcRect, SDL_Rect *dstRect) {
    dstRect->x = srcRect.Left() * mult_ + appAnchorX_;
    dstRect->y = srcRect.Top() * mult_ + appAnchorY_;
    dstRect->w = srcRect.Width() * mult_;
    dstRect->h = srcRect.Height() * mult_;
}

void SDLGUIWindowImp::transform(const GUIPoint &srcPoint, int *x, int *y) {
    *x = appAnchorX_ + srcPoint._x * mult_;
    *y = appAnchorY_ + srcPoint._y * mult_;
}

void SDLGUIWindowImp::DrawString(const char *string, GUIPoint &pos,
                                 GUITextProperties &p, bool overlay) {

    int len = int(strlen(string));
    int xx, yy;
    transform(pos, &xx, &yy);

    if ((!framebuffer_ || scaleToHeight_) && updateCount_ < MAX_OVERLAYS) {
        SDL_Rect *area = updateRects_ + updateCount_++;
        area->x = xx;
        area->y = yy - (p.extendBackgroundTop1_ ? 1 : 0);
        area->h = 8 * mult_ + (p.extendBackgroundTop1_ ? 1 : 0);
        area->w = len * 8 * mult_;
    }

    if (p.extendBackgroundTop1_ && yy > 0) {
        SDL_Rect extension = {xx, yy - 1, len * 8 * mult_, 1};
        SDL_FillRect(surface_, &extension, currentColor_);
    }

    for (int l = 0; l < len; l++) {
        bool useCache = false;
        if (cacheFonts_ && (currentColor_ == foregroundColor_) &&
            (!p.invert_)) {
            useCache = true;
        }

        if (useCache) {
            SDL_Rect srcRect;
            srcRect.x = 0;
            srcRect.y = 0;
            srcRect.w = 8 * mult_;
            srcRect.h = 8 * mult_;

            SDL_Rect dstRect;
            dstRect.x = xx;
            dstRect.y = yy;
            dstRect.w = 8 * mult_;
            dstRect.h = 8 * mult_;

            unsigned int fontID = string[l];
            if (fontID < FONT_COUNT) {
                SDL_BlitSurface(fonts[fontID], &srcRect, surface_, &dstRect);
            }
        } else {
            // prepare bg & fg pixel ptr
            int pixelSize = surface_->format->BytesPerPixel;
            unsigned char *bgPtr = (unsigned char *)&backgroundColor_;
            unsigned char *fgPtr = (unsigned char *)&currentColor_;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
            bgPtr += (4 - pixelSize);
            fgPtr += (4 - pixelSize);
#endif
            const unsigned char *src = font + (string[l] * 8);
            unsigned char *dest = ((unsigned char *)surface_->pixels) +
                                  (yy * surface_->pitch) + xx * pixelSize;

            for (int y = 0; y < 8; y++) {
                for (int n = 0; n < mult_; n++) {
                    for (int x = 0; x < 8; x++) {
                        const int shift =
                            p.indicatorEdge_ ==
                                    GUITextProperties::INDICATOR_EDGE_LEFT
                                ? -1
                                : (p.indicatorEdge_ ==
                                           GUITextProperties::
                                               INDICATOR_EDGE_RIGHT_SHIFT_LEFT
                                       ? 1
                                       : 0);
                        const int sourceX = x + shift;
                        const bool sourcePixel =
                            sourceX >= 0 && sourceX < 8 ? src[sourceX] : true;
                        unsigned char *pxlPtr =
                            (sourcePixel ^ (unsigned char)p.invert_) ? bgPtr
                                                                     : fgPtr;
                        ;
                        for (int m = 0; m < mult_; m++) {
                            memcpy(dest, pxlPtr, pixelSize);
                            dest += pixelSize;
                        }
                    }
                    dest += surface_->pitch - 8 * pixelSize * mult_;
                }
                if (y < 7)
                    src += FONT_WIDTH;
            }
        }
        xx += 8 * mult_;
    }
}

void SDLGUIWindowImp::DrawRect(GUIRect &r) {
    SDL_Rect rect;
    transform(r, &rect);
    SDL_FillRect(surface_, &rect, currentColor_);
    updateCount_ = MAX_OVERLAYS;
};

void SDLGUIWindowImp::Clear(GUIColor &c, bool overlay) {
    SDL_Rect rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = screenRect_.Width();
    rect.h = screenRect_.Height();

    Uint32 newBg =
        SDL_MapRGB(surface_->format, c._r & 0xFF, c._g & 0xFF, c._b & 0xFF);
    if (newBg != backgroundColor_) {
        backgroundColor_ = newBg;
        if (cacheFonts_) {
            prepareFullFonts();
        }
    }
    SDL_FillRect(surface_, &rect, backgroundColor_);

    if (!framebuffer_ || scaleToHeight_) {
        SDL_Rect *area = updateRects_;
        area->x = rect.x;
        area->y = rect.y;
        area->w = rect.w;
        area->h = rect.h;
        updateCount_ = 1;
    }
}

void SDLGUIWindowImp::ClearRect(GUIRect &r) {
    SDL_Rect rect;
    transform(r, &rect);
    SDL_FillRect(surface_, &rect, backgroundColor_);
}

// To the app we might have a smaller window
// than the effective one (PSP)

GUIRect SDLGUIWindowImp::GetRect() {
    return GUIRect(0, 0, appWidth, appHeight);
}

// Pushback a SDL event to specify screen has to be redrawn.

void SDLGUIWindowImp::Invalidate() {
    SDL_Event event = {};
    // A logical update can reuse the window contents. A native expose cannot.
    event.type = SDL_USEREVENT;
    SDL_PushEvent(&event);
}

void SDLGUIWindowImp::SetColor(GUIColor &c) {
    currentColor_ =
        SDL_MapRGB(surface_->format, c._r & 0xFF, c._g & 0xFF, c._b & 0xFF);
}

void SDLGUIWindowImp::Lock() {
    if (framebuffer_) {
        return;
    }

    if (SDL_MUSTLOCK(surface_)) {
        SDL_LockSurface(surface_);
    }
}

void SDLGUIWindowImp::Unlock() {
    if (framebuffer_) {
        return;
    }

    if (SDL_MUSTLOCK(surface_)) {
        SDL_UnlockSurface(surface_);
    }
}

void SDLGUIWindowImp::SetRenderSize(int width, int height) {
    if (renderArea_.w != width || renderArea_.h != height) {
        renderArea_.w = width;
        renderArea_.h = height;
        updateCount_ = MAX_OVERLAYS;
    }
}

void SDLGUIWindowImp::ToggleFullscreen() {
    if (!windowed_)
        return;

    const Uint32 flags = SDL_GetWindowFlags(window_);
    const bool fullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
    if (SDL_SetWindowFullscreen(
            window_, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP) == 0) {
        if (fullscreen)
            SDL_SetWindowSize(window_, appWidth, windowHeight);
        updateCount_ = MAX_OVERLAYS;
        ProcessExpose();
    }
}

void SDLGUIWindowImp::Flush() {
    if (scaleToHeight_) {
        if (updateCount_) {
            SDL_Surface *windowSurface = SDL_GetWindowSurface(window_);
            if (windowSurface) {
                SDL_Rect destination;
                const int displayHeight =
                    appWidth == 480 ? windowHeight : surface_->h;
                destination.h = windowSurface->h;
                destination.w = surface_->w * destination.h / displayHeight;
                if (destination.w > windowSurface->w) {
                    destination.w = windowSurface->w;
                    destination.h = displayHeight * destination.w / surface_->w;
                }
                destination.x = (windowSurface->w - destination.w) / 2;
                destination.y = windowSurface->h - destination.h;
                if (appWidth != 480)
                    destination.y /= 2;
                Uint8 r, g, b;
                SDL_GetRGB(backgroundColor_, surface_->format, &r, &g, &b);
                SDL_FillRect(windowSurface, NULL,
                             SDL_MapRGB(windowSurface->format, r, g, b));
                SDL_BlitScaled(surface_, &renderArea_, windowSurface,
                               &destination);
                SDL_UpdateWindowSurface(window_);
            }
        }
        updateCount_ = 0;
        return;
    }
    // blit partial updates on resource constrained platforms
    if ((!framebuffer_) && (updateCount_ != 0)) {
        if (updateCount_ < MAX_OVERLAYS) {
            SDL_UpdateWindowSurfaceRects(window_, updateRects_, updateCount_);
        } else {
            SDL_Rect updateRect;
            updateRect.x = screenRect_.Left();
            updateRect.y = screenRect_.Top();
            updateRect.w = screenRect_.Width();
            updateRect.h = screenRect_.Height();
            SDL_UpdateWindowSurfaceRects(window_, &updateRect, 1);
        }
    }
    updateCount_ = 0;
}

void SDLGUIWindowImp::ProcessExpose() {
    updateCount_ = MAX_OVERLAYS;
    // Expose and resize events will cause a new surface to be needed.
    if (!scaleToHeight_)
        surface_ = SDL_GetWindowSurface(window_);
    _window->Update();
}

void SDLGUIWindowImp::ProcessQuit() {
    GUIPoint p;
    GUIEvent e(p, ET_SYSQUIT);
    _window->DispatchEvent(e);
};

void SDLGUIWindowImp::PushEvent(GUIEvent &event) {
    SDL_Event sdlevent;
    sdlevent.type = SDL_USEREVENT;
    sdlevent.user.data1 = &event;
    SDL_PushEvent(&sdlevent);
};

void SDLGUIWindowImp::ProcessUserEvent(SDL_Event &event) {
    GUIEvent *guiEvent = (GUIEvent *)event.user.data1;
    if (!guiEvent) {
        _window->Update();
        return;
    }
    _window->DispatchEvent(*guiEvent);
    delete (guiEvent);
}
