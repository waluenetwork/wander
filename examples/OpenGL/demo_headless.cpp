#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <iostream>

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>

#include "wander.h"

struct HeadlessContext {
    Display* display;
    GLXContext context;
    Window window;
    bool valid;
};

HeadlessContext createHeadlessContext() {
    HeadlessContext ctx = {0};
    
    ctx.display = XOpenDisplay(":99");
    if (!ctx.display) {
        printf("ERROR: Cannot open X11 display\n");
        return ctx;
    }
    
    int visual_attribs[] = {
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_DOUBLEBUFFER, True,
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_ALPHA_SIZE, 8,
        GLX_DEPTH_SIZE, 24,
        None
    };
    
    int fbcount;
    GLXFBConfig* fbc = glXChooseFBConfig(ctx.display, DefaultScreen(ctx.display), visual_attribs, &fbcount);
    if (!fbc) {
        printf("ERROR: Cannot get framebuffer config\n");
        XCloseDisplay(ctx.display);
        return ctx;
    }
    
    XVisualInfo* vi = glXGetVisualFromFBConfig(ctx.display, fbc[0]);
    Window root = RootWindow(ctx.display, vi->screen);
    
    XSetWindowAttributes swa;
    swa.colormap = XCreateColormap(ctx.display, root, vi->visual, AllocNone);
    swa.event_mask = ExposureMask | KeyPressMask;
    
    ctx.window = XCreateWindow(ctx.display, root, 0, 0, 800, 600, 0, vi->depth,
                               InputOutput, vi->visual, CWColormap | CWEventMask, &swa);
    
    ctx.context = glXCreateNewContext(ctx.display, fbc[0], GLX_RGBA_TYPE, 0, True);
    if (!ctx.context) {
        printf("ERROR: Cannot create OpenGL context\n");
        XDestroyWindow(ctx.display, ctx.window);
        XCloseDisplay(ctx.display);
        return ctx;
    }
    
    if (!glXMakeCurrent(ctx.display, ctx.window, ctx.context)) {
        printf("ERROR: Cannot make OpenGL context current\n");
        glXDestroyContext(ctx.display, ctx.context);
        XDestroyWindow(ctx.display, ctx.window);
        XCloseDisplay(ctx.display);
        return ctx;
    }
    
    ctx.valid = true;
    printf("SUCCESS: Created headless OpenGL context\n");
    return ctx;
}

void destroyHeadlessContext(HeadlessContext& ctx) {
    if (ctx.valid) {
        glXMakeCurrent(ctx.display, None, NULL);
        glXDestroyContext(ctx.display, ctx.context);
        XDestroyWindow(ctx.display, ctx.window);
        XCloseDisplay(ctx.display);
    }
}

int main() {
    printf("=== Testing LoadFromFile with headless OpenGL context ===\n");
    
    HeadlessContext ctx = createHeadlessContext();
    if (!ctx.valid) {
        printf("ERROR: Failed to create headless OpenGL context\n");
        return 1;
    }
    
    printf("OpenGL Version: %s\n", glGetString(GL_VERSION));
    printf("OpenGL Renderer: %s\n", glGetString(GL_RENDERER));
    
    printf("Creating wander PAL...\n");
    const auto pal = wander::Factory::CreatePal(wander::EPalType::OpenGL, (void*)ctx.window);
    if (!pal) {
        printf("ERROR: Failed to create wander PAL\n");
        destroyHeadlessContext(ctx);
        return 1;
    }
    
    printf("Creating wander Runtime...\n");
    auto runtime = wander::Factory::CreateRuntime(pal);
    if (!runtime) {
        printf("ERROR: Failed to create wander Runtime\n");
        pal->Release();
        destroyHeadlessContext(ctx);
        return 1;
    }
    
    printf("Testing LoadFromFile with Building.rlt...\n");
    auto renderlet_id = runtime->LoadFromFile(L"../Building.rlt", "start");
    printf("LoadFromFile returned renderlet_id: %d\n", renderlet_id);
    
    if (renderlet_id <= 0) {
        printf("ERROR: LoadFromFile failed for Building.rlt\n");
        printf("Testing LoadFromFile with Vector.rlt...\n");
        renderlet_id = runtime->LoadFromFile(L"../Vector.rlt", "start");
        printf("LoadFromFile (Vector.rlt) returned renderlet_id: %d\n", renderlet_id);
        
        if (renderlet_id <= 0) {
            printf("ERROR: Both renderlet files failed to load\n");
            runtime->Release();
            pal->Release();
            destroyHeadlessContext(ctx);
            return 1;
        }
    }
    
    printf("SUCCESS: LoadFromFile worked without segmentation fault!\n");
    printf("Renderlet ID: %d\n", renderlet_id);
    
    printf("Testing Render function...\n");
    auto tree_id = runtime->Render(renderlet_id);
    printf("Render returned tree_id: %d\n", tree_id);
    
    if (tree_id > 0) {
        printf("SUCCESS: Render function worked!\n");
        
        printf("Testing GetRenderTree...\n");
        const auto tree = runtime->GetRenderTree(tree_id);
        if (tree) {
            printf("SUCCESS: GetRenderTree worked! Tree length: %d\n", tree->Length());
        } else {
            printf("WARNING: GetRenderTree returned null\n");
        }
        
        runtime->DestroyRenderTree(tree_id);
    } else {
        printf("WARNING: Render function failed\n");
    }
    
    runtime->Unload(renderlet_id);
    runtime->Release();
    pal->Release();
    destroyHeadlessContext(ctx);
    
    printf("=== LoadFromFile test completed successfully ===\n");
    return 0;
}
