import llvm from '../..';

function buildModule(jit: llvm.LLJIT) {
    const context = new llvm.LLVMContext();
    const module = new llvm.Module('jitted', context);
    module.setTargetTriple(jit.getTargetTriple());
    module.setDataLayout(jit.getDataLayoutStr());
    const builder = new llvm.IRBuilder(context);
    const i32 = builder.getInt32Ty();
    const i64 = builder.getInt64Ty();
    const ptr = builder.getPtrTy();

    const addOne = llvm.Function.Create(llvm.FunctionType.get(i32, [i32], false), llvm.Function.LinkageTypes.ExternalLinkage, 'addOne', module);
    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', addOne));
    builder.CreateRet(builder.CreateAdd(addOne.getArg(0), builder.getInt32(1)));

    const strlen = module.getOrInsertFunction('strlen', llvm.FunctionType.get(i64, [ptr], false));
    const hostLength = llvm.Function.Create(llvm.FunctionType.get(i32, false), llvm.Function.LinkageTypes.ExternalLinkage, 'hostLength', module);
    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', hostLength));
    const length = builder.CreateCall(strlen, [builder.CreateGlobalString('resolved in the host process', 'text', 0, module)]);
    builder.CreateRet(builder.CreateTrunc(length, i32));

    const main = llvm.Function.Create(llvm.FunctionType.get(i32, [i32, ptr], false), llvm.Function.LinkageTypes.ExternalLinkage, 'main', module);
    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', main));
    builder.CreateRet(main.getArg(0));
    return module;
}

describe('Test LLJIT', () => {
    beforeAll(() => {
        llvm.InitializeNativeTarget();
        llvm.InitializeNativeTargetAsmPrinter();
    });

    test('compiles a module, resolves host symbols and calls the JITed functions', () => {
        using jit = new llvm.LLJIT();
        const module = buildModule(jit);
        jit.addModule(module);
        expect(module.getFunction('addOne')).toBeInstanceOf(llvm.Function);
        expect(jit.runAsIntFunction('addOne', 41)).toBe(42);
        expect(jit.runAsVoidFunction('hostLength')).toBe('resolved in the host process'.length);
        expect(jit.runAsMain('main', ['a', 'b', 'c'])).toBe(4);
        expect(typeof jit.lookup('addOne')).toBe('bigint');
        expect(jit.lookup('addOne')).not.toBe(0n);
    });

    test('defineSymbol makes an address available to JITed code', () => {
        using jit = new llvm.LLJIT();
        jit.addModule(buildModule(jit));
        jit.defineSymbol('increment', jit.lookup('addOne'));
        expect(jit.runAsIntFunction('increment', 1)).toBe(2);
    });

    test('lookup, duplicate definitions and dispose report errors', () => {
        const jit = new llvm.LLJIT();
        expect(() => jit.lookup('noSuchSymbol')).toThrow('LLJIT.lookup: ');
        jit.addModule(buildModule(jit));
        expect(() => jit.addModule(buildModule(jit))).toThrow('LLJIT.addModule: ');
        expect(jit[Symbol.dispose]).toBe(jit.dispose);
        jit.dispose();
        expect(() => jit.lookup('addOne')).toThrow('LLJIT has been disposed');
        expect(() => jit.dispose()).toThrow('LLJIT has been disposed');
    });
});
