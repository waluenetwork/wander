use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int};
use std::path::Path;
use wasmtime::*;
use wasmtime_wasi::WasiCtxBuilder;
use anyhow::Result;

// WASI-GFX imports following graphtime pattern
use wasi_graphics_context_wasmtime::WasiGraphicsContextCtx;
use wasi_surface_wasmtime::WasiSurfaceCtx;
use wasi_frame_buffer_wasmtime::WasiFrameBufferCtx;
use wasi_webgpu_wasmtime::WasiWebGpuCtx;

pub struct WanderGfxRuntime {
    engine: Engine,
    linker: Linker<WanderHostState>,
}

pub struct WanderHostState {
    wasi: wasmtime_wasi::WasiCtx,
    graphics_context: WasiGraphicsContextCtx,
    surface: WasiSurfaceCtx,
    frame_buffer: WasiFrameBufferCtx,
    webgpu: WasiWebGpuCtx,
}

impl WanderGfxRuntime {
    pub fn new() -> Result<Self> {
        let mut config = Config::new();
        config.wasm_component_model(true);
        config.async_support(false);
        
        let engine = Engine::new(&config)?;
        let mut linker = Linker::new(&engine);
        
        // Add WASI core functionality
        wasmtime_wasi::add_to_linker(&mut linker, |state: &mut WanderHostState| &mut state.wasi)?;
        
        // Add WASI-GFX extensions
        wasi_graphics_context_wasmtime::add_to_linker(&mut linker, |state: &mut WanderHostState| &mut state.graphics_context)?;
        wasi_surface_wasmtime::add_to_linker(&mut linker, |state: &mut WanderHostState| &mut state.surface)?;
        wasi_frame_buffer_wasmtime::add_to_linker(&mut linker, |state: &mut WanderHostState| &mut state.frame_buffer)?;
        wasi_webgpu_wasmtime::add_to_linker(&mut linker, |state: &mut WanderHostState| &mut state.webgpu)?;
        
        Ok(WanderGfxRuntime { engine, linker })
    }
    
    pub fn load_renderlet(&mut self, wasm_path: &str, function_name: &str) -> Result<i32> {
        // Read WASM file
        let wasm_bytes = std::fs::read(wasm_path)?;
        
        // Create component from bytes
        let component = Component::new(&self.engine, &wasm_bytes)?;
        
        // Create host state with headless configuration
        let wasi = WasiCtxBuilder::new()
            .inherit_stdio()
            .build();
            
        let graphics_context = WasiGraphicsContextCtx::new();
        let surface = WasiSurfaceCtx::new();
        let frame_buffer = WasiFrameBufferCtx::new();
        let webgpu = WasiWebGpuCtx::new();
        
        let host_state = WanderHostState {
            wasi,
            graphics_context,
            surface,
            frame_buffer,
            webgpu,
        };
        
        // Create store and instantiate
        let mut store = Store::new(&self.engine, host_state);
        let instance = self.linker.instantiate(&mut store, &component)?;
        
        // Try to call the specified function or default entry point
        if !function_name.is_empty() {
            if let Ok(func) = instance.get_typed_func::<(), ()>(&mut store, function_name) {
                func.call(&mut store, ())?;
            }
        }
        
        // Return positive renderlet ID to indicate success
        Ok(1)
    }
}

// Global runtime instance
static mut RUNTIME: Option<WanderGfxRuntime> = None;
static mut RUNTIME_INITIALIZED: bool = false;

fn get_or_create_runtime() -> Result<&'static mut WanderGfxRuntime> {
    unsafe {
        if !RUNTIME_INITIALIZED {
            RUNTIME = Some(WanderGfxRuntime::new()?);
            RUNTIME_INITIALIZED = true;
        }
        Ok(RUNTIME.as_mut().unwrap())
    }
}

// C FFI interface for wander.cpp
#[no_mangle]
pub extern "C" fn wander_load_renderlet_with_gfx(
    path: *const c_char,
    function: *const c_char
) -> c_int {
    if path.is_null() {
        return -1;
    }
    
    let path_str = unsafe {
        match CStr::from_ptr(path).to_str() {
            Ok(s) => s,
            Err(_) => return -2,
        }
    };
    
    let function_str = if function.is_null() {
        ""
    } else {
        unsafe {
            match CStr::from_ptr(function).to_str() {
                Ok(s) => s,
                Err(_) => "",
            }
        }
    };
    
    match get_or_create_runtime() {
        Ok(runtime) => {
            match runtime.load_renderlet(path_str, function_str) {
                Ok(renderlet_id) => renderlet_id,
                Err(_) => -3,
            }
        }
        Err(_) => -4,
    }
}

// Initialize function for C++ to call
#[no_mangle]
pub extern "C" fn wander_gfx_initialize() -> c_int {
    match get_or_create_runtime() {
        Ok(_) => 0,
        Err(_) => -1,
    }
}

// Cleanup function
#[no_mangle]
pub extern "C" fn wander_gfx_cleanup() {
    unsafe {
        RUNTIME = None;
        RUNTIME_INITIALIZED = false;
    }
}
