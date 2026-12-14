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
