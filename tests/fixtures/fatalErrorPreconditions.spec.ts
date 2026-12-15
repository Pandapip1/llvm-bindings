import llvm from '../..';

function brokenModule(context: llvm.LLVMContext) {
    const module = new llvm.Module('broken', context);
    const fn = llvm.Function.Create(llvm.FunctionType.get(llvm.Type.getVoidTy(context), false), llvm.Function.LinkageTypes.ExternalLinkage, 'noTerminator', module);
    llvm.BasicBlock.Create(context, 'entry', fn);
    return module;
}

describe('Test JavaScript errors instead of LLVM fatal errors', () => {
    const triple = 'x86_64-unknown-linux-gnu';
    let machine: llvm.TargetMachine;

    beforeAll(() => {
        llvm.InitializeAllTargetInfos();
        llvm.InitializeAllTargets();
        llvm.InitializeAllTargetMCs();
        llvm.InitializeAllAsmPrinters();
        machine = llvm.TargetRegistry.lookupTarget(triple)!.createTargetMachine(triple, 'generic');
    });

    test('emitting a module without the target data layout throws', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('noLayout', context);
        expect(() => machine.emitToBuffer(module, llvm.CodeGenFileType.Object)).toThrow('does not match the target');
        expect(() => machine.emitToFile(module, 'unused.o', llvm.CodeGenFileType.Object)).toThrow('does not match the target');
    });

    test('a module layout that only adds non-integral address spaces can be emitted', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('nonIntegral', context);
        const layout = machine.createDataLayout().getStringRepresentation();
        module.setDataLayout(`${layout}-ni:64`);
        const tracked = llvm.PointerType.get(context, 64);
        const fn = llvm.Function.Create(llvm.FunctionType.get(tracked, [tracked], false), llvm.Function.LinkageTypes.ExternalLinkage, 'identity', module);
        const builder = new llvm.IRBuilder(llvm.BasicBlock.Create(context, 'entry', fn));
        builder.CreateRet(fn.getArg(0));
        expect(machine.emitToBuffer(module, llvm.CodeGenFileType.Object).length).toBeGreaterThan(0);
    });

    test('a module layout that differs in anything but added non-integral address spaces throws', () => {
        const layout = machine.createDataLayout().getStringRepresentation();
        const withLayout = (text: string) => {
            const module = new llvm.Module('otherLayout', new llvm.LLVMContext());
            module.setDataLayout(text);
            return module;
        };
        expect(() => machine.emitToBuffer(withLayout(`${layout}-p64:32:32-ni:64`), llvm.CodeGenFileType.Object)).toThrow('does not match the target');
        expect(() => machine.emitToBuffer(withLayout(layout.replace('S128', 'S64')), llvm.CodeGenFileType.Object)).toThrow('does not match the target');
    });

    test('emitting an invalid module throws with the verifier message', () => {
        const module = brokenModule(new llvm.LLVMContext());
        module.setDataLayout(machine.createDataLayout());
        expect(() => machine.emitToBuffer(module, llvm.CodeGenFileType.Object)).toThrow('Module is not valid IR and cannot be compiled');
    });

    test('running passes on an invalid module throws', () => {
        expect(() => new llvm.ModulePassManager(llvm.OptimizationLevel.O2).run(brokenModule(new llvm.LLVMContext()))).toThrow('ModulePassManager.run: the module is not valid IR');
    });

    test('an invalid data layout string throws', () => {
        expect(() => new llvm.DataLayout('not a layout')).toThrow('DataLayout: ');
        expect(() => new llvm.Module('badLayout', new llvm.LLVMContext()).setDataLayout('not a layout')).toThrow('Module.setDataLayout: ');
    });

    test('Intrinsic.getDeclaration checks the intrinsic ID and its overload types', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('intrinsics', context);
        expect(() => llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.memcpy)).toThrow('is overloaded and needs its overload types');
        expect(() => llvm.Intrinsic.getDeclaration(module, llvm.Intrinsic.debugtrap, [llvm.Type.getInt32Ty(context)])).toThrow('is not overloaded and takes no types');
        expect(() => llvm.Intrinsic.getDeclaration(module, 0)).toThrow('is not an intrinsic ID');
        expect(() => llvm.Intrinsic.getDeclaration(module, 1e9)).toThrow('is not an intrinsic ID');
    });
});
