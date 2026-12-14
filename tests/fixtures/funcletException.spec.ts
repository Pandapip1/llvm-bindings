import llvm from '../..';

describe('Test funclet based exception handling', () => {
    test('builds catchswitch, catchpad, catchret, cleanuppad and cleanupret and emits a COFF object', () => {
        llvm.InitializeAllTargetInfos();
        llvm.InitializeAllTargets();
        llvm.InitializeAllTargetMCs();
        llvm.InitializeAllAsmPrinters();
        const triple = 'x86_64-pc-windows-msvc';
        const machine = llvm.TargetRegistry.lookupTarget(triple)!.createTargetMachine(triple, 'generic');

        const context = new llvm.LLVMContext();
        const module = new llvm.Module('funclets', context);
        module.setTargetTriple(triple);
        module.setDataLayout(machine.createDataLayout());
        const builder = new llvm.IRBuilder(context);
        const voidType = builder.getVoidTy();
        const i32 = builder.getInt32Ty();
        const ptr = builder.getPtrTy();

        const personality = module.getOrInsertFunction('__CxxFrameHandler3', llvm.FunctionType.get(i32, true));
        const mayThrow = module.getOrInsertFunction('mayThrow', llvm.FunctionType.get(voidType, false));
        const fn = llvm.Function.Create(llvm.FunctionType.get(i32, false), llvm.Function.LinkageTypes.ExternalLinkage, 'guarded', module);
        fn.setPersonalityFn(personality.getCallee() as llvm.Constant);

        const entry = llvm.BasicBlock.Create(context, 'entry', fn);
        const cleanupCall = llvm.BasicBlock.Create(context, 'cleanup.call', fn);
        const cleanup = llvm.BasicBlock.Create(context, 'cleanup', fn);
        const dispatch = llvm.BasicBlock.Create(context, 'catch.dispatch', fn);
        const handler = llvm.BasicBlock.Create(context, 'catch', fn);
        const caught = llvm.BasicBlock.Create(context, 'caught', fn);
        const done = llvm.BasicBlock.Create(context, 'done', fn);

        builder.SetInsertPoint(entry);
        builder.CreateInvoke(mayThrow, done, cleanup);

        builder.SetInsertPoint(cleanup);
        const cleanupPad = builder.CreateCleanupPad(llvm.ConstantTokenNone.get(context), [], 'cleanup.pad');
        expect(cleanupPad).toBeInstanceOf(llvm.CleanupPadInst);
        builder.CreateBr(cleanupCall);
        builder.SetInsertPoint(cleanupCall);
        expect(builder.CreateCleanupRet(cleanupPad, dispatch)).toBeInstanceOf(llvm.CleanupReturnInst);

        builder.SetInsertPoint(dispatch);
        const catchSwitch = builder.CreateCatchSwitch(llvm.ConstantTokenNone.get(context), null, 1, 'catch.switch');
        expect(catchSwitch).toBeInstanceOf(llvm.CatchSwitchInst);
        catchSwitch.addHandler(handler);

        builder.SetInsertPoint(handler);
        const catchPad = builder.CreateCatchPad(catchSwitch, [llvm.ConstantPointerNull.get(ptr), builder.getInt32(64), llvm.ConstantPointerNull.get(ptr)], 'catch.pad');
        expect(catchPad).toBeInstanceOf(llvm.CatchPadInst);
        expect(builder.CreateCatchRet(catchPad, caught)).toBeInstanceOf(llvm.CatchReturnInst);

        builder.SetInsertPoint(caught);
        builder.CreateRet(builder.getInt32(1));
        builder.SetInsertPoint(done);
        builder.CreateRet(builder.getInt32(0));

        expect(llvm.verifyModule(module)).toBe(false);
        const ir = module.print();
        expect(ir).toContain('%cleanup.pad = cleanuppad within none []');
        expect(ir).toContain('cleanupret from %cleanup.pad unwind label %catch.dispatch');
        expect(ir).toContain('%catch.switch = catchswitch within none [label %catch] unwind to caller');
        expect(ir).toContain('%catch.pad = catchpad within %catch.switch [ptr null, i32 64, ptr null]');
        expect(ir).toContain('catchret from %catch.pad to label %caught');

        const object = machine.emitToBuffer(module, llvm.CodeGenFileType.Object);
        expect(object.readUInt16LE(0)).toBe(0x8664);
    });

    test('wrong arguments throw', () => {
        const context = new llvm.LLVMContext();
        const builder = new llvm.IRBuilder(context) as any;
        expect(() => builder.CreateCatchSwitch()).toThrow('IRBuilder.CreateCatchSwitch needs to be called with');
        expect(() => builder.CreateCatchPad(null)).toThrow('IRBuilder.CreateCatchPad needs to be called with');
        expect(() => builder.CreateCleanupPad(llvm.ConstantTokenNone.get(context), [1])).toThrow('IRBuilder.CreateCleanupPad needs to be called with');
        expect(() => builder.CreateCatchRet()).toThrow('IRBuilder.CreateCatchRet needs to be called with');
        expect(() => builder.CreateCleanupRet()).toThrow('IRBuilder.CreateCleanupRet needs to be called with');
    });
});
