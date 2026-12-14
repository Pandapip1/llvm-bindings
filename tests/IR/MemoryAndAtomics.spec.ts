import llvm from '../..';

function buildFunction(name: string) {
    const context = new llvm.LLVMContext();
    const module = new llvm.Module(name, context);
    const builder = new llvm.IRBuilder(context);
    const ptrTy = llvm.PointerType.getUnqual(context);
    const fnType = llvm.FunctionType.get(builder.getVoidTy(), [ptrTy, ptrTy], false);
    const fn = llvm.Function.Create(fnType, llvm.Function.LinkageTypes.ExternalLinkage, name, module);
    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
    return { context, module, builder, fn };
}

describe('IRBuilder memory intrinsics, atomics and tail calls', () => {
    test('CreateMemCpy, CreateMemMove and CreateMemSet call the memory intrinsics', () => {
        const { module, builder, fn } = buildFunction('memory');
        const size = builder.getInt64(16);
        expect(builder.CreateMemCpy(fn.getArg(0), 8, fn.getArg(1), 8, size)).toBeInstanceOf(llvm.CallInst);
        expect(builder.CreateMemMove(fn.getArg(0), 1, fn.getArg(1), 1, size, true)).toBeInstanceOf(llvm.CallInst);
        expect(builder.CreateMemSet(fn.getArg(0), builder.getInt8(0), size, 4)).toBeInstanceOf(llvm.CallInst);
        builder.CreateRetVoid();
        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).toContain('call void @llvm.memcpy.p0.p0.i64(ptr align 8 %0, ptr align 8 %1, i64 16, i1 false)');
        expect(ir).toContain('call void @llvm.memmove.p0.p0.i64(ptr align 1 %0, ptr align 1 %1, i64 16, i1 true)');
        expect(ir).toContain('call void @llvm.memset.p0.i64(ptr align 4 %0, i8 0, i64 16, i1 false)');
    });

    test('CreateAtomicCmpXchg and CreateFence build atomic instructions', () => {
        const { module, builder, fn } = buildFunction('atomics');
        const { SequentiallyConsistent, Acquire } = llvm.AtomicOrdering;
        const cmpXchg = builder.CreateAtomicCmpXchg(fn.getArg(0), builder.getInt32(1), builder.getInt32(2), 4, SequentiallyConsistent, Acquire);
        expect(cmpXchg).toBeInstanceOf(llvm.AtomicCmpXchgInst);
        expect(builder.CreateFence(SequentiallyConsistent)).toBeInstanceOf(llvm.FenceInst);
        builder.CreateRetVoid();
        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).toContain('cmpxchg ptr %0, i32 1, i32 2 seq_cst acquire, align 4');
        expect(ir).toContain('fence seq_cst');
    });

    test('CallInst tail call kinds', () => {
        const { module, builder, fn } = buildFunction('tail');
        const call = builder.CreateCall(fn, [fn.getArg(0), fn.getArg(1)]);
        expect(call.isTailCall()).toBe(false);
        call.setTailCall();
        expect(call.isTailCall()).toBe(true);
        expect(call.getTailCallKind()).toBe(llvm.CallInst.TailCallKind.TCK_Tail);
        call.setTailCallKind(llvm.CallInst.TailCallKind.TCK_MustTail);
        expect(call.isMustTailCall()).toBe(true);
        builder.CreateRetVoid();
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('musttail call void @tail(ptr %0, ptr %1)');
        call.setTailCall(false);
        expect(call.getTailCallKind()).toBe(llvm.CallInst.TailCallKind.TCK_None);
        expect(() => call.setTailCallKind(4)).toThrow('CallInst.setTailCallKind needs to be called with');
    });

    test('Wrong arguments throw', () => {
        const { builder, fn } = buildFunction('errors');
        const anyBuilder = builder as any;
        expect(() => anyBuilder.CreateMemCpy(fn.getArg(0), 1, fn.getArg(1), 1)).toThrow('IRBuilder.CreateMemCpy needs to be called with');
        expect(() => anyBuilder.CreateMemSet(fn.getArg(0))).toThrow('IRBuilder.CreateMemSet needs to be called with');
        expect(() => anyBuilder.CreateAtomicCmpXchg(fn.getArg(0))).toThrow('IRBuilder.CreateAtomicCmpXchg needs to be called with');
        expect(() => anyBuilder.CreateFence('seq_cst')).toThrow('IRBuilder.CreateFence needs to be called with');
    });
});
