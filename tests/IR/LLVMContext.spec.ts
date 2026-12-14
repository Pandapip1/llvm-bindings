import llvm from '../..';

describe('Test LLVMContext', () => {
    test('Test llvm.LLVMContext.constructor', () => {
        const context = new llvm.LLVMContext();
        expect(context).toBeInstanceOf(llvm.LLVMContext);
    });

    test('Test llvm.LLVMContext.dispose', () => {
        const context = new llvm.LLVMContext();
        context.dispose();
        expect(() => new llvm.Module('disposed', context)).toThrow('LLVMContext has been disposed');
        expect(() => context.dispose()).toThrow('LLVMContext has been disposed');
    });

    test('Test llvm.LLVMContext[Symbol.dispose]', () => {
        const context = new llvm.LLVMContext();
        expect(context[Symbol.dispose]).toBe(context.dispose);
        context[Symbol.dispose]();
        expect(() => context.dispose()).toThrow('LLVMContext has been disposed');
    });

    test('Test modules and builders keep a disposed LLVMContext alive', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('alive', context);
        const builder = new llvm.IRBuilder(context);
        const func = llvm.Function.Create(llvm.FunctionType.get(builder.getInt32Ty(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'answer', module);
        const entry = llvm.BasicBlock.Create(context, 'entry', func);
        context.dispose();
        builder.SetInsertPoint(entry);
        builder.CreateRet(builder.getInt32(42));
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('ret i32 42');
    });
});
