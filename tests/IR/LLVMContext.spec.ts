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

describe("Test that garbage collection frees LLVM objects without waiting for the event loop", () => {
    test("a synchronous loop that builds, emits and drops modules keeps its memory flat", () => {
        const script = [
            `const llvm = require("bindings")({ bindings: "llvm-bindings", module_root: ${JSON.stringify(require("path").resolve(__dirname, "../.."))} });`,
            "llvm.InitializeNativeTarget();",
            "llvm.InitializeNativeTargetAsmPrinter();",
            "const triple = llvm.config.LLVM_DEFAULT_TARGET_TRIPLE;",
            "const machine = llvm.TargetRegistry.lookupTarget(triple).createTargetMachine(triple, \"generic\");",
            "const build = (i) => {",
            "    const context = new llvm.LLVMContext();",
            "    const module = new llvm.Module(`m${i}`, context);",
            "    module.setDataLayout(machine.createDataLayout());",
            "    const builder = new llvm.IRBuilder(context);",
            "    const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getInt32Ty(), false), llvm.Function.LinkageTypes.ExternalLinkage, \"main\", module);",
            "    builder.SetInsertPoint(llvm.BasicBlock.Create(context, \"entry\", fn));",
            "    builder.CreateRet(builder.getInt32(42));",
            "    machine.emitToBuffer(module, llvm.CodeGenFileType.Object);",
            "};",
            "const run = (from, count) => { for (let i = from; i < from + count; i++) { build(i); if (i % 100 === 0) gc(); } gc(); return process.memoryUsage.rss(); };",
            "const warm = run(0, 500);",
            "console.log(run(500, 3000) - warm);",
        ].join("\n");
        const result = require("child_process").spawnSync(process.execPath, ["--expose-gc", "-e", script], { encoding: "utf8" });
        expect(result.status).toBe(0);
        expect(Number(result.stdout.trim())).toBeLessThan(32 * 1024 * 1024);
    });
});
