import llvm from '../..';

function setup(name: string) {
    const context = new llvm.LLVMContext();
    const module = new llvm.Module(name, context);
    const builder = new llvm.IRBuilder(context);
    return { context, module, builder };
}

describe('Test linkage, visibility and dso_local', () => {
    test('Function and GlobalVariable change linkage, visibility and dso_local', () => {
        const { context, module, builder } = setup('linkage');
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getVoidTy(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'f', module);
        expect(fn.getLinkage()).toBe(llvm.Function.LinkageTypes.ExternalLinkage);
        fn.setVisibility(llvm.GlobalValue.VisibilityTypes.HiddenVisibility);
        expect(fn.getVisibility()).toBe(llvm.GlobalValue.VisibilityTypes.HiddenVisibility);
        expect(fn.isDSOLocal()).toBe(true);
        builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
        builder.CreateRetVoid();
        fn.setLinkage(llvm.Function.LinkageTypes.InternalLinkage);
        expect(fn.getLinkage()).toBe(llvm.Function.LinkageTypes.InternalLinkage);
        const g = new llvm.GlobalVariable(module, builder.getInt32Ty(), false, llvm.GlobalValue.LinkageTypes.ExternalLinkage, builder.getInt32(1), 'g');
        expect(g.isDSOLocal()).toBe(false);
        g.setDSOLocal(true);
        expect(g.isDSOLocal()).toBe(true);
        expect(llvm.verifyModule(module)).toBe(false);
    });

    test('a local symbol keeps default visibility and stays dso_local', () => {
        const { module, builder } = setup('local');
        const g = new llvm.GlobalVariable(module, builder.getInt32Ty(), false, llvm.GlobalValue.LinkageTypes.InternalLinkage, builder.getInt32(1), 'g');
        expect(() => g.setVisibility(llvm.GlobalValue.VisibilityTypes.HiddenVisibility)).toThrow('GlobalValue.setVisibility needs to be called with');
        expect(() => g.setDSOLocal(false)).toThrow('GlobalValue.setDSOLocal needs to be called with');
        expect(() => g.setLinkage(99)).toThrow('GlobalValue.setLinkage needs to be called with');
    });
});

describe('Test sections and alignment', () => {
    test('GlobalVariable and Function take a section and an alignment', () => {
        const { module, builder } = setup('sections');
        const g = new llvm.GlobalVariable(module, builder.getInt64Ty(), false, llvm.GlobalValue.LinkageTypes.ExternalLinkage, builder.getInt64(7), 'table');
        g.setSection('tsnc_liveness');
        g.setAlignment(16);
        expect(g.getSection()).toBe('tsnc_liveness');
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getVoidTy(), false), llvm.Function.LinkageTypes.ExternalLinkage, 'f', module);
        fn.setSection('.text.hot');
        expect(fn.getSection()).toBe('.text.hot');
        expect(module.print()).toContain('@table = global i64 7, section "tsnc_liveness", align 16');
        expect(() => g.setAlignment(3)).toThrow('GlobalObject.setAlignment needs to be called with');
        expect(() => g.setAlignment(0)).toThrow('GlobalObject.setAlignment needs to be called with');
    });
});

describe('Test call-site calling conventions', () => {
    test('CallInst and InvokeInst carry tailcc', () => {
        const { context, module, builder } = setup('callconv');
        const i64 = builder.getInt64Ty();
        const callee = llvm.Function.Create(llvm.FunctionType.get(i64, [i64], false), llvm.Function.LinkageTypes.ExternalLinkage, 'callee', module);
        callee.setCallingConv(llvm.CallingConv.Tail);
        const caller = llvm.Function.Create(llvm.FunctionType.get(i64, [i64], false), llvm.Function.LinkageTypes.ExternalLinkage, 'caller', module);
        caller.setCallingConv(llvm.CallingConv.Tail);
        builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', caller));
        const call = builder.CreateCall(callee, [caller.getArg(0)]);
        call.setCallingConv(llvm.CallingConv.Tail);
        call.setTailCallKind(llvm.CallInst.TailCallKind.TCK_MustTail);
        expect(call.getCallingConv()).toBe(llvm.CallingConv.Tail);
        builder.CreateRet(call);
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('musttail call tailcc i64 @callee(i64 %0)');

        const personality = module.getOrInsertFunction('__gxx_personality_v0', llvm.FunctionType.get(builder.getInt32Ty(), true));
        const thrower = llvm.Function.Create(llvm.FunctionType.get(i64, [i64], false), llvm.Function.LinkageTypes.ExternalLinkage, 'thrower', module);
        thrower.setPersonalityFn(personality.getCallee() as llvm.Constant);
        const entry = llvm.BasicBlock.Create(context, 'entry', thrower);
        const normal = llvm.BasicBlock.Create(context, 'normal', thrower);
        const unwind = llvm.BasicBlock.Create(context, 'unwind', thrower);
        builder.SetInsertPoint(entry);
        const invoke = builder.CreateInvoke(callee, normal, unwind, [thrower.getArg(0)]);
        invoke.setCallingConv(llvm.CallingConv.Tail);
        expect(invoke.getCallingConv()).toBe(llvm.CallingConv.Tail);
        builder.SetInsertPoint(normal);
        builder.CreateRet(invoke);
        builder.SetInsertPoint(unwind);
        const pad = builder.CreateLandingPad(llvm.StructType.get(context, [builder.getPtrTy(), builder.getInt32Ty()]), 0);
        pad.setCleanup(true);
        builder.CreateResume(pad);
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('invoke tailcc i64 @callee(i64 %0)');
        expect(() => call.setCallingConv(-1)).toThrow('CallInst.setCallingConv needs to be called with');
    });
});

describe('Test indirect invoke', () => {
    test('CreateInvoke takes a function type and any callee value', () => {
        const { context, module, builder } = setup('indirect');
        const i64 = builder.getInt64Ty();
        const ptr = builder.getPtrTy();
        const calleeType = llvm.FunctionType.get(i64, [i64], false);
        const personality = module.getOrInsertFunction('__gxx_personality_v0', llvm.FunctionType.get(builder.getInt32Ty(), true));
        const fn = llvm.Function.Create(llvm.FunctionType.get(i64, [ptr, i64], false), llvm.Function.LinkageTypes.ExternalLinkage, 'f', module);
        fn.setPersonalityFn(personality.getCallee() as llvm.Constant);
        const entry = llvm.BasicBlock.Create(context, 'entry', fn);
        const normal = llvm.BasicBlock.Create(context, 'normal', fn);
        const unwind = llvm.BasicBlock.Create(context, 'unwind', fn);
        builder.SetInsertPoint(entry);
        const code = builder.CreateLoad(ptr, fn.getArg(0), 'code');
        const invoke = builder.CreateInvoke(calleeType, code, normal, unwind, [fn.getArg(1)], 'r');
        invoke.setCallingConv(llvm.CallingConv.Tail);
        builder.SetInsertPoint(normal);
        builder.CreateRet(invoke);
        builder.SetInsertPoint(unwind);
        const pad = builder.CreateLandingPad(llvm.StructType.get(context, [ptr, builder.getInt32Ty()]), 0);
        pad.setCleanup(true);
        builder.CreateResume(pad);
        expect(llvm.verifyModule(module)).toBe(false);
        expect(module.print()).toContain('%r = invoke tailcc i64 %code(i64 %1)');
    });
});

describe('Test metadata', () => {
    test('branch weights, ranges and TBAA tags attach to instructions', () => {
        const { context, module, builder } = setup('metadata');
        const md = new llvm.MDBuilder(context);
        const i64 = builder.getInt64Ty();
        const ptr = builder.getPtrTy();
        const fn = llvm.Function.Create(llvm.FunctionType.get(i64, [ptr], false), llvm.Function.LinkageTypes.ExternalLinkage, 'f', module);
        const entry = llvm.BasicBlock.Create(context, 'entry', fn);
        const hot = llvm.BasicBlock.Create(context, 'hot', fn);
        const cold = llvm.BasicBlock.Create(context, 'cold', fn);
        builder.SetInsertPoint(entry);
        const load = builder.CreateLoad(i64, fn.getArg(0), 'w') as llvm.LoadInst;
        load.setMetadata('range', md.createRange(new llvm.APInt(64, 0), new llvm.APInt(64, 16)));
        const root = md.createTBAARoot('tsnc');
        const word = md.createTBAAScalarTypeNode('rcword', root);
        load.setMetadata('tbaa', md.createTBAAStructTagNode(word, word, 0));
        const branch = builder.CreateCondBr(builder.CreateICmpEQ(load, builder.getInt64(0)), hot, cold) as llvm.BranchInst;
        branch.setMetadata('prof', md.createBranchWeights(2000, 1));
        builder.SetInsertPoint(hot);
        builder.CreateRet(load);
        builder.SetInsertPoint(cold);
        builder.CreateRet(builder.getInt64(1));
        expect(llvm.verifyModule(module)).toBe(false);
        const text = module.print();
        expect(text).toContain('!range');
        expect(text).toContain('!tbaa');
        expect(text).toContain('!{!"branch_weights", i32 2000, i32 1}');
        branch.setMetadata('prof', null);
        expect(module.print()).not.toContain('branch_weights');
        expect(() => md.createBranchWeights(-1, 1)).toThrow('MDBuilder.createBranchWeights needs to be called with');
        expect(() => md.createRange(new llvm.APInt(64, 3), new llvm.APInt(64, 3))).toThrow('MDBuilder.createRange needs to be called with');
    });

    test('MDBuilder is counted while alive', () => {
        const before = llvm.getLiveObjectCounts().MDBuilder;
        const context = new llvm.LLVMContext();
        const md = new llvm.MDBuilder(context);
        expect(llvm.getLiveObjectCounts().MDBuilder).toBe(before + 1);
        expect(md).toBeInstanceOf(llvm.MDBuilder);
    });
});

describe('Test ordered and unordered float compares', () => {
    test('CreateFCmpORD and CreateFCmpUNO build fcmp ord and fcmp uno', () => {
        const { context, module, builder } = setup('fcmp');
        const double = builder.getDoubleTy();
        const fn = llvm.Function.Create(llvm.FunctionType.get(builder.getInt1Ty(), [double, double], false), llvm.Function.LinkageTypes.ExternalLinkage, 'f', module);
        builder.SetInsertPoint(llvm.BasicBlock.Create(context, 'entry', fn));
        const ord = builder.CreateFCmpORD(fn.getArg(0), fn.getArg(1), 'ord');
        const uno = builder.CreateFCmpUNO(fn.getArg(0), fn.getArg(1), 'uno');
        builder.CreateRet(builder.CreateAnd(ord, uno));
        expect(llvm.verifyModule(module)).toBe(false);
        const text = module.print();
        expect(text).toContain('%ord = fcmp ord double %0, %1');
        expect(text).toContain('%uno = fcmp uno double %0, %1');
    });
});

describe('Test constant pointer casts', () => {
    test('ptrtoint, inttoptr and addrspacecast fold into constant initialisers', () => {
        const { context, module, builder } = setup('casts');
        const i64 = builder.getInt64Ty();
        const cell = new llvm.GlobalVariable(module, i64, false, llvm.GlobalValue.LinkageTypes.InternalLinkage, builder.getInt64(1), 'cell');
        const word = llvm.ConstantExpr.getPtrToInt(cell, i64);
        new llvm.GlobalVariable(module, i64, false, llvm.GlobalValue.LinkageTypes.InternalLinkage, word, 'word');
        const tracked = llvm.PointerType.get(context, 1);
        const asTracked = llvm.ConstantExpr.getAddrSpaceCast(cell, tracked);
        new llvm.GlobalVariable(module, tracked, false, llvm.GlobalValue.LinkageTypes.InternalLinkage, asTracked, 'ref');
        const back = llvm.ConstantExpr.getIntToPtr(builder.getInt64(16), builder.getPtrTy());
        new llvm.GlobalVariable(module, builder.getPtrTy(), false, llvm.GlobalValue.LinkageTypes.InternalLinkage, back, 'raw');
        expect(llvm.verifyModule(module)).toBe(false);
        const text = module.print();
        expect(text).toContain('@word = internal global i64 ptrtoint (ptr @cell to i64)');
        expect(text).toContain('@ref = internal global ptr addrspace(1) addrspacecast (ptr @cell to ptr addrspace(1))');
        expect(text).toContain('@raw = internal global ptr inttoptr (i64 16 to ptr)');
        expect(() => llvm.ConstantExpr.getPtrToInt(builder.getInt64(1), i64)).toThrow('ConstantExpr.getPtrToInt needs to be called with');
        expect(() => llvm.ConstantExpr.getAddrSpaceCast(cell, builder.getPtrTy())).toThrow('ConstantExpr.getAddrSpaceCast needs to be called with');
    });
});
