#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <iostream>

#include "wander.h"

int main()
{
    printf("=== Testing LoadFromFile functionality without GUI ===\n");
    
    printf("Creating PAL...\n");
    void* dummy_window = (void*)0x1; // Use a dummy pointer instead of nullptr
    const auto pal = wander::Factory::CreatePal(wander::EPalType::OpenGL, dummy_window);
    if (!pal) {
        printf("ERROR: Failed to create PAL\n");
        return 1;
    }
    
    printf("Creating Runtime...\n");
    auto runtime = wander::Factory::CreateRuntime(pal);
    if (!runtime) {
        printf("ERROR: Failed to create Runtime\n");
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
    
    printf("=== LoadFromFile test completed successfully ===\n");
    return 0;
}
