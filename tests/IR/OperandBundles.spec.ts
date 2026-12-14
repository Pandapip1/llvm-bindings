import llvm from '../..';

function setup(name: string) {
    llvm.InitializeAllTargetInfos();
    llvm.InitializeAllTargets();
    llvm.InitializeAllTargetMCs();
    llvm.InitializeAllAsmPrinters();
    const triple = 'x86_64-unknown-linux-gnu';
    const machine = llvm.TargetRegistry.lookupTarget(triple)!.createTargetMachine(triple, 'generic');
    const context = new llvm.LLVMContext();
    const module = new llvm.Module(name, context);
    module.setTargetTriple(triple);
    module.setDataLayout(machine.createDataLayout());
    const builder = new llvm.IRBuilder(context);
    return { context, module, builder, machine };
}

describe('Test operand bundles, deoptimization and stack maps', () => {
    test('OperandBundleDef carries a tag and inputs', () => {
        const { builder } = setup('bundle');
        const bundle = new llvm.OperandBundleDef('deopt', [builder.getInt32(1), builder.getInt64(2)]);
        expect(bundle.getTag()).toBe('deopt');
        expect(bundle.input_size()).toBe(2);
        expect(() => new (llvm.OperandBundleDef as any)('deopt', [1])).toThrow('OperandBundleDef.constructor needs to be called with');
    });

    test('CreateCall and CreateInvoke attach operand bundles, and llvm.experimental.deoptimize lowers', () => {
        const { context, module, builder, machine } = setup('deopt');
        const i32 = builder.getInt32Ty();
        const callee = module.getOrInsertFunction('slowPath', llvm.FunctionType.get(i32, [i32], false));
        const fn = llvm.Function.Create(llvm.FunctionType.get(i32, [i32], false), llvm.Function.LinkageTypes.ExternalLinkage, 'speculated', module);
        const entry = llvm.BasicBlock.Create(context, 'entry', fn);
        const deopt = llvm.BasicBlock.Create(context, 'deopt', fn);
        const fast = llvm.BasicBlock.Create(context, 'fast', fn);
        builder.SetInsertPoint(entry);
        const call = builder.CreateCall(callee, [fn.getArg(0)], [new llvm.OperandBundleDef('deopt', [builder.getInt32(7), fn.getArg(0)])], 'checked');
        expect(call).toBeInstanceOf(llvm.CallInst);
        builder.CreateCondBr(builder.CreateICmpSLT(call, builder.getInt32(0)), deopt, fast);

        builder.SetInsertPoint(deopt);
        const deoptimize = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.experimental_deoptimize, [i32]);
        const reason = builder.CreateCall(deoptimize, [], [new llvm.OperandBundleDef('deopt', [builder.getInt32(8), fn.getArg(0)])]);
        builder.CreateRet(reason);

        builder.SetInsertPoint(fast);
        builder.CreateRet(call);

        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).toContain('%checked = call i32 @slowPath(i32 %0) [ "deopt"(i32 7, i32 %0) ]');
        expect(ir).toContain('call i32 (...) @llvm.experimental.deoptimize.i32() [ "deopt"(i32 8, i32 %0) ]');
        expect(machine.emitToBuffer(module, llvm.CodeGenFileType.Assembly).toString()).toContain('__llvm_deoptimize');
    });

    test('llvm.experimental.stackmap and llvm.experimental.patchpoint emit a stack map section', () => {
        const { context, module, builder, machine } = setup('stackmap');
        const i64 = builder.getInt64Ty();
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getVoidTy(), [i64, builder.getPtrTy()], false), llvm.Function.LinkageTypes.ExternalLinkage, 'patchable', module);
        builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
        const stackmap = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.experimental_stackmap);
        builder.CreateCall(stackmap, [builder.getInt64(1), builder.getInt32(0), fn.getArg(0)]);
        const patchpoint = llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.experimental_patchpoint_void);
        builder.CreateCall(patchpoint, [builder.getInt64(2), builder.getInt32(16), fn.getArg(1), builder.getInt32(0)]);
        builder.CreateRetVoid();
        expect(llvm.verifyModule(module)).toBe(false);
        const assembly = machine.emitToBuffer(module, llvm.CodeGenFileType.Assembly).toString();
        expect(assembly).toContain('.llvm_stackmaps');
    });

    test('Intrinsic.lookupIntrinsicID and Function GC names', () => {
        const { context, module } = setup('lookup');
        expect(llvm.Intrinsic.lookupIntrinsicID('llvm.experimental.stackmap')).toBe(llvm.Intrinsic.experimental_stackmap);
        expect(llvm.Intrinsic.lookupIntrinsicID('llvm.experimental.gc.statepoint')).toBe(llvm.Intrinsic.experimental_gc_statepoint);
        expect(llvm.Intrinsic.lookupIntrinsicID('llvm.no.such.intrinsic')).toBe(0);
        const fn = llvm.Function.Create(llvm.FunctionType.get(llvm.Type.getVoidTy(context), false), llvm.Function.LinkageTypes.ExternalLinkage, 'collected', module);
        expect(fn.hasGC()).toBe(false);
        expect(fn.getGC()).toBeNull();
        fn.setGC('statepoint-example');
        expect(fn.getGC()).toBe('statepoint-example');
        fn.clearGC();
        expect(fn.hasGC()).toBe(false);
    });
});
