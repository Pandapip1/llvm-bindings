import llvm from '../..';

function buildModule() {
    const context = new llvm.LLVMContext();
    const module = new llvm.Module('passes', context);
    const builder = new llvm.IRBuilder(context);
    const i32 = builder.getInt32Ty();
    const fn = llvm.Function.Create(llvm.FunctionType.get(i32, false), llvm.Function.LinkageTypes.ExternalLinkage, 'answer', module);
    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
    const slot = builder.CreateAlloca(i32, null, 'slot');
    builder.CreateStore(builder.getInt32(40), slot);
    const loaded = builder.CreateLoad(i32, slot, 'loaded');
    builder.CreateRet(builder.CreateAdd(loaded, builder.getInt32(2)));
    return module;
}

describe('Test llvm.runPasses', () => {
    test('runs the default<O2> pipeline', () => {
        const module = buildModule();
        llvm.runPasses(module, 'default<O2>');
        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).not.toContain('alloca');
        expect(ir).toContain('ret i32 42');
    });

    test('runs an explicit function pipeline with a TargetMachine', () => {
        llvm.InitializeAllTargetInfos();
        llvm.InitializeAllTargets();
        llvm.InitializeAllTargetMCs();
        const target = llvm.TargetRegistry.lookupTarget('x86_64-unknown-linux-gnu')!;
        const machine = target.createTargetMachine('x86_64-unknown-linux-gnu', 'generic');
        const module = buildModule();
        module.setTargetTriple('x86_64-unknown-linux-gnu');
        module.setDataLayout(machine.createDataLayout());
        llvm.runPasses(module, 'function(sroa,instcombine)', machine);
        expect(module.print()).toContain('ret i32 42');
    });

    test('throws for a module that is not valid IR', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('broken', context);
        const fn = llvm.Function.Create(llvm.FunctionType.get(llvm.Type.getVoidTy(context), false), llvm.Function.LinkageTypes.ExternalLinkage, 'noTerminator', module);
        llvm.BasicBlock.Create(context, 'entry', fn);
        expect(() => llvm.runPasses(module, 'default<O2>')).toThrow('runPasses: the module is not valid IR');
    });

    test('throws for a pipeline that does not parse', () => {
        expect(() => llvm.runPasses(buildModule(), 'no-such-pass')).toThrow('runPasses: unknown pass name');
        expect(() => (llvm as any).runPasses(buildModule())).toThrow('runPasses needs to be called with');
    });
});
