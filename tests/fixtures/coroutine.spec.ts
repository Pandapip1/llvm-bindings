import llvm from '../..';

// A switch-resumed coroutine that prints n, n + 1, ... each time it is resumed.
function buildCounter(context: llvm.LLVMContext, module: llvm.Module) {
    const builder = new llvm.IRBuilder(context);
    const i8 = builder.getInt8Ty();
    const i32 = builder.getInt32Ty();
    const ptr = builder.getPtrTy();
    const token = llvm.Type.getTokenTy(context);
    const none = llvm.ConstantTokenNone.get(context);
    const nullPtr = llvm.ConstantPointerNull.get(ptr);

    const print = module.getOrInsertFunction('print', llvm.FunctionType.get(builder.getVoidTy(), [i32], false));
    const malloc = module.getOrInsertFunction('malloc', llvm.FunctionType.get(ptr, [i32], false));
    const free = module.getOrInsertFunction('free', llvm.FunctionType.get(builder.getVoidTy(), [ptr], false));
    const coroId = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_id);
    const coroSize = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_size, [i32]);
    const coroBegin = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_begin);
    const coroSuspend = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_suspend);
    const coroFree = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_free);
    const coroEnd = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.coro_end);
    expect(token.isTokenTy()).toBe(true);

    const fn = llvm.Function.Create(llvm.FunctionType.get(ptr, [i32], false), llvm.Function.LinkageTypes.ExternalLinkage, 'counter', module);
    fn.addFnAttr(llvm.Attribute.AttrKind.PresplitCoroutine);
    const entry = llvm.BasicBlock.Create(context, 'entry', fn);
    const loop = llvm.BasicBlock.Create(context, 'loop', fn);
    const resume = llvm.BasicBlock.Create(context, 'resume', fn);
    const cleanup = llvm.BasicBlock.Create(context, 'cleanup', fn);
    const suspend = llvm.BasicBlock.Create(context, 'suspend', fn);

    builder.SetInsertPoint(entry);
    const id = builder.CreateCall(coroId, [builder.getInt32(0), nullPtr, nullPtr, nullPtr], 'id');
    const frame = builder.CreateCall(malloc, [builder.CreateCall(coroSize, [], 'size')], 'frame');
    const handle = builder.CreateCall(coroBegin, [id, frame], 'handle');
    builder.CreateBr(loop);

    builder.SetInsertPoint(loop);
    const counter = builder.CreatePHI(i32, 2, 'counter');
    builder.CreateCall(print, [counter]);
    const state = builder.CreateCall(coroSuspend, [none, llvm.ConstantInt.getFalse(context)], 'state');
    const dispatch = builder.CreateSwitch(state, suspend, 2);
    dispatch.addCase(llvm.ConstantInt.get(i8, 0), resume);
    dispatch.addCase(llvm.ConstantInt.get(i8, 1), cleanup);

    builder.SetInsertPoint(resume);
    const next = builder.CreateAdd(counter, builder.getInt32(1), 'next');
    builder.CreateBr(loop);
    counter.addIncoming(fn.getArg(0), entry);
    counter.addIncoming(next, resume);

    builder.SetInsertPoint(cleanup);
    builder.CreateCall(free, [builder.CreateCall(coroFree, [id, handle], 'memory')]);
    builder.CreateBr(suspend);

    builder.SetInsertPoint(suspend);
    builder.CreateCall(coroEnd, [handle, llvm.ConstantInt.getFalse(context), none]);
    builder.CreateRet(handle);
    return fn;
}

describe('Test coroutines', () => {
    test('the coroutine passes split a presplitcoroutine function', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('coroutine', context);
        buildCounter(context, module);
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('presplitcoroutine');

        new llvm.ModulePassManager(llvm.OptimizationLevel.O0).run(module);

        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).not.toContain('@llvm.coro.suspend');
        expect(ir).toMatch(/define internal (fastcc )?void @counter\.resume\(ptr/);
        expect(ir).toMatch(/define internal (fastcc )?void @counter\.destroy\(ptr/);
    });
});
