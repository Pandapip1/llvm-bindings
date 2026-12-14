import llvm from '../..';

/**
 * Builds a minimal IR setup with debug info needed to call insertDeclare /
 * insertDbgValueIntrinsic:
 *   - a void(i32) function with a DISubprogram
 *   - an entry basic block containing an alloca for the parameter
 *   - a DILocalVariable for that parameter
 *   - an empty DIExpression
 *   - a DILocation pointing into the function's scope
 */
function buildDebugSetup() {
    const context = new llvm.LLVMContext();
    const theModule = new llvm.Module('DIBuilderTest', context);
    const diBuilder = new llvm.DIBuilder(theModule);

    const diFile = diBuilder.createFile('test.ts', '/src');
    const diCU = diBuilder.createCompileUnit(
        llvm.dwarf.SourceLanguage.DW_LANG_C,
        diFile,
        'llvm-bindings-test',
        false,
        '',
        0
    );

    const builder = new llvm.IRBuilder(context);

    // Build a simple void(i32) function
    const i32Ty = llvm.Type.getInt32Ty(context);
    const fnType = llvm.FunctionType.get(llvm.Type.getVoidTy(context), [i32Ty], false);
    const fn = llvm.Function.Create(fnType, llvm.Function.LinkageTypes.ExternalLinkage, 'testFn', theModule);

    // Attach debug info to the function
    const diIntTy = diBuilder.createBasicType('int', 32, llvm.dwarf.TypeKind.DW_ATE_signed);
    const diParamTypes = diBuilder.getOrCreateTypeArray([diIntTy]);
    const diSubroutineTy = diBuilder.createSubroutineType(diParamTypes);
    const diSubprogram = diBuilder.createFunction(
        diCU,
        'testFn',
        'testFn',
        diFile,
        1,
        diSubroutineTy,
        1,
        llvm.DINode.DIFlags.FlagZero,
        llvm.DISubprogram.DISPFlags.SPFlagDefinition
    );
    fn.setSubprogram(diSubprogram);

    // Build the entry block with an alloca for the parameter
    const entryBB = llvm.BasicBlock.Create(context, 'entry', fn);
    builder.SetInsertPoint(entryBB);
    const storage = builder.CreateAlloca(i32Ty, null, 'x');

    const diVar = diBuilder.createParameterVariable(
        diSubprogram,
        'x',
        1,
        diFile,
        1,
        diIntTy
    );
    const diExpr = diBuilder.createExpression();
    const diLoc = llvm.DILocation.get(context, 1, 0, diSubprogram);

    return { context, theModule, diBuilder, builder, fn, entryBB, storage, diVar, diExpr, diLoc };
}

describe('DIBuilder', () => {
    describe('insertDeclare', () => {
        test('inserts into a BasicBlock and returns an Instruction', () => {
            const { context, theModule, diBuilder, builder, fn, entryBB, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();

            // Add a terminator so the block is valid
            builder.CreateRetVoid();

            const result = diBuilder.insertDeclare(storage, diVar, diExpr, diLoc, entryBB);
            diBuilder.finalize();

            expect(result).toBeInstanceOf(llvm.Instruction);
        });

        test('inserts before an Instruction and returns an Instruction', () => {
            const { theModule, diBuilder, builder, fn, entryBB, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();

            const retInst = builder.CreateRetVoid();

            const result = diBuilder.insertDeclare(storage, diVar, diExpr, diLoc, retInst);
            diBuilder.finalize();

            expect(result).toBeInstanceOf(llvm.Instruction);
        });

        test('throws on wrong argument types', () => {
            const { theModule, diBuilder, builder, entryBB, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();
            builder.CreateRetVoid();

            const insertDeclare = diBuilder.insertDeclare.bind(diBuilder) as any;
            expect(() => insertDeclare()).toThrow();
            expect(() => insertDeclare(storage, diVar, diExpr, diLoc)).toThrow();
        });
    });

    describe('insertDbgValueIntrinsic', () => {
        test('inserts into a BasicBlock and returns an Instruction', () => {
            const { theModule, diBuilder, builder, fn, entryBB, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();

            builder.CreateRetVoid();

            const result = diBuilder.insertDbgValueIntrinsic(storage, diVar, diExpr, diLoc, entryBB);
            diBuilder.finalize();

            expect(result).toBeInstanceOf(llvm.Instruction);
        });

        test('inserts before an Instruction and returns an Instruction', () => {
            const { theModule, diBuilder, builder, fn, entryBB, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();

            const retInst = builder.CreateRetVoid();

            const result = diBuilder.insertDbgValueIntrinsic(storage, diVar, diExpr, diLoc, retInst);
            diBuilder.finalize();

            expect(result).toBeInstanceOf(llvm.Instruction);
        });

        test('throws on wrong argument types', () => {
            const { theModule, diBuilder, builder, storage, diVar, diExpr, diLoc } =
                buildDebugSetup();
            builder.CreateRetVoid();

            const insertDbgValue = diBuilder.insertDbgValueIntrinsic.bind(diBuilder) as any;
            expect(() => insertDbgValue()).toThrow();
            expect(() => insertDbgValue(storage, diVar, diExpr, diLoc)).toThrow();
        });
    });
});

describe('Test DIBuilder composite and derived types', () => {
    test('createPointerType, createMemberType, createStructType and createArrayType describe a struct', () => {
        const context = new llvm.LLVMContext();
        const theModule = new llvm.Module('DIBuilderTypes', context);
        const diBuilder = new llvm.DIBuilder(theModule);
        const diFile = diBuilder.createFile('types.ts', '/src');
        const diCU = diBuilder.createCompileUnit(llvm.dwarf.SourceLanguage.DW_LANG_C, diFile, 'llvm-bindings-test', false, '', 0);

        const diIntTy = diBuilder.createBasicType('int', 32, llvm.dwarf.TypeKind.DW_ATE_signed);
        const diIntPtrTy = diBuilder.createPointerType(diIntTy, 64, 64, 'intptr');
        const diVoidPtrTy = diBuilder.createPointerType(null, 64);
        const diArrayTy = diBuilder.createArrayType(4 * 32, 32, diIntTy, [4]);
        expect(diIntPtrTy).toBeInstanceOf(llvm.DIDerivedType);
        expect(diVoidPtrTy).toBeInstanceOf(llvm.DIDerivedType);
        expect(diArrayTy).toBeInstanceOf(llvm.DICompositeType);

        const flags = llvm.DINode.DIFlags.FlagZero;
        const members = [
            diBuilder.createMemberType(diCU, 'count', diFile, 2, 32, 32, 0, flags, diIntTy),
            diBuilder.createMemberType(diCU, 'next', diFile, 3, 64, 64, 64, flags, diIntPtrTy),
            diBuilder.createMemberType(diCU, 'items', diFile, 4, 128, 32, 128, flags, diArrayTy),
        ];
        const diStructTy = diBuilder.createStructType(diCU, 'Node', diFile, 1, 256, 64, flags, null, members);
        expect(diStructTy).toBeInstanceOf(llvm.DICompositeType);

        const global = new llvm.GlobalVariable(theModule, llvm.Type.getInt32Ty(context), false, llvm.Function.LinkageTypes.ExternalLinkage, llvm.ConstantInt.get(llvm.Type.getInt32Ty(context), 0), 'node');
        global.addDebugInfo(diBuilder.createGlobalVariableExpression(diCU, 'node', 'node', diFile, 5, diStructTy, false));
        diBuilder.finalize();
        expect(llvm.verifyModule(theModule)).toBe(false);

        const ir = theModule.print();
        expect(ir).toContain('!DICompositeType(tag: DW_TAG_structure_type, name: "Node"');
        expect(ir).toContain('!DIDerivedType(tag: DW_TAG_member, name: "next"');
        expect(ir).toContain('!DIDerivedType(tag: DW_TAG_pointer_type, name: "intptr"');
        expect(ir).toContain('!DICompositeType(tag: DW_TAG_array_type');
        expect(ir).toContain('!DISubrange(count: 4');
    });

    test('createStructType throws for elements that are not debug types', () => {
        const context = new llvm.LLVMContext();
        const diBuilder = new llvm.DIBuilder(new llvm.Module('DIBuilderTypeErrors', context));
        const diFile = diBuilder.createFile('types.ts', '/src');
        const createStructType = diBuilder.createStructType.bind(diBuilder) as any;
        expect(() => createStructType(diFile, 'Bad', diFile, 1, 0, 0, 0, null, [1])).toThrow('DIBuilder.createStructType needs to be called with');
    });
});
