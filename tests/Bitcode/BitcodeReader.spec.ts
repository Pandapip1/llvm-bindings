import fs from 'fs';
import path from 'path';
import llvm from '../..';

describe('Test BitcodeReader', () => {
    test('Test llvm.WriteBitcodeToBuffer and llvm.parseBitcodeFile round trip a module in memory', () => {
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('roundTrip', context);
        const builder = new llvm.IRBuilder(context);
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getInt32Ty(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'answer', module);
        builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
        builder.CreateRet(builder.getInt32(42));

        const bitcode = llvm.WriteBitcodeToBuffer(module);
        expect(bitcode.subarray(0, 4).toString('latin1')).toBe('BC\xc0\xde');

        const parsed = llvm.parseBitcodeFile(bitcode, new llvm.LLVMContext());
        expect(parsed).toBeInstanceOf(llvm.Module);
        expect(llvm.verifyModule(parsed)).toBe(false);
        expect(parsed.print()).toContain('ret i32 42');
    });

    test('Test llvm.parseBitcodeFile reads a bitcode file loaded into memory', () => {
        const bitcode = fs.readFileSync(path.join(__dirname, '../fixtures/bitcode/add.bc'));
        const module = llvm.parseBitcodeFile(bitcode, new llvm.LLVMContext());
        expect(module.getFunction('add')).toBeInstanceOf(llvm.Function);
    });

    test('Test llvm.parseBitcodeFile throws for invalid bitcode', () => {
        expect(() => llvm.parseBitcodeFile(Buffer.from('not bitcode'), new llvm.LLVMContext())).toThrow('parseBitcodeFile: ');
        expect(() => (llvm as any).parseBitcodeFile('not a buffer', new llvm.LLVMContext())).toThrow('parseBitcodeFile needs to be called with');
    });
});
