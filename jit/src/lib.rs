use cranelift::prelude::*;
use cranelift_codegen::ir::InstBuilder;
use cranelift_frontend::FunctionBuilder;
use cranelift_frontend::FunctionBuilderContext;
use cranelift_jit::{JITBuilder, JITModule};
use cranelift_module::{Linkage, Module};
use std::os::raw::c_void;

/// Compiles `fn(a: i64, b: i64) -> i64 { a + b }` into executable code.
/// Returns null on failure. The pointer stays valid for the process lifetime.
#[no_mangle]
pub extern "C" fn npp_jit_compile_add() -> *mut c_void {
    let builder = match JITBuilder::new(cranelift_module::default_libcall_names()) {
        Ok(b) => b,
        Err(_) => return std::ptr::null_mut(),
    };
    let mut module = JITModule::new(builder);
    let call_conv = module.target_config().default_call_conv;

    let mut signature = Signature::new(call_conv);
    signature.params.push(AbiParam::new(types::I64));
    signature.params.push(AbiParam::new(types::I64));
    signature.returns.push(AbiParam::new(types::I64));

    let func_id = match module.declare_function("npp_jit_add", Linkage::Export, &signature) {
        Ok(id) => id,
        Err(_) => return std::ptr::null_mut(),
    };

    let mut ctx = module.make_context();
    ctx.func.signature = signature;
    let mut fb_ctx = FunctionBuilderContext::new();
    {
        let mut fb = FunctionBuilder::new(&mut ctx.func, &mut fb_ctx);
        let block = fb.create_block();
        fb.switch_to_block(block);
        fb.append_block_params_for_function_params(block);
        let a = fb.block_params(block)[0];
        let b = fb.block_params(block)[1];
        let sum = fb.ins().iadd(a, b);
        fb.ins().return_(&[sum]);
        fb.seal_all_blocks();
        fb.finalize(module.isa().frontend_config());
    }

    if module.define_function(func_id, &mut ctx).is_err() {
        return std::ptr::null_mut();
    }
    if module.finalize_definitions().is_err() {
        return std::ptr::null_mut();
    }
    module.get_finalized_function(func_id) as *mut c_void
}
