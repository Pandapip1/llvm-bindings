import path from 'path';
import { spawnSync } from 'child_process';
import llvm from '../..';

describe('Test llvm.getLiveObjectCounts', () => {
    test('counts objects while they are alive', () => {
        const before = llvm.getLiveObjectCounts();
        const context = new llvm.LLVMContext();
        const module = new llvm.Module('counted', context);
        const builder = new llvm.IRBuilder(context);
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getVoidTy(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'counted', module);
        const during = llvm.getLiveObjectCounts();
        expect(during.LLVMContext).toBe(before.LLVMContext + 1);
        expect(during.Module).toBe(before.Module + 1);
        expect(during.IRBuilder).toBe(before.IRBuilder + 1);
        expect(during.handles).toBeGreaterThan(before.handles);
        expect(fn).toBeInstanceOf(llvm.Function);
    });

    test('every count returns to zero after dispose and garbage collection', () => {
        const script = [
            `const llvm = require('bindings')({ bindings: 'llvm-bindings', module_root: ${JSON.stringify(path.resolve(__dirname, '../..'))} });`,
            'llvm.InitializeNativeTarget();',
            'llvm.InitializeNativeTargetAsmPrinter();',
            'const build = () => {',
            '    const triple = llvm.config.LLVM_DEFAULT_TARGET_TRIPLE;',
            "    const machine = llvm.TargetRegistry.lookupTarget(triple).createTargetMachine(triple, 'generic');",
            '    const context = new llvm.LLVMContext();',
            "    const module = new llvm.Module('m', context);",
            '    module.setDataLayout(machine.createDataLayout());',
            '    const builder = new llvm.IRBuilder(context);',
            "    const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getInt32Ty(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'main', module);",
            "    builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));",
            '    builder.CreateRet(builder.getInt32(42));',
            '    machine.emitToBuffer(module, llvm.CodeGenFileType.Object);',
            '    module.dispose();',
            '    context.dispose();',
            '    machine.dispose();',
            '};',
            'for (let i = 0; i < 100; i++) build();',
            'gc();',
            'gc();',
            'console.log(JSON.stringify(llvm.getLiveObjectCounts()));',
        ].join('\n');
        const result = spawnSync(process.execPath, ['--expose-gc', '-e', script], { encoding: 'utf8' });
        expect(result.status).toBe(0);
        const counts = JSON.parse(result.stdout) as Record<string, number>;
        for (const [kind, count] of Object.entries(counts)) {
            expect([kind, count]).toEqual([kind, 0]);
        }
    });
});
