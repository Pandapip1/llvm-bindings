import llvm from '../..';

describe('Test llvm.sys', () => {
    beforeAll(() => {
        llvm.InitializeNativeTarget();
    });

    test('Test llvm.sys.getDefaultTargetTriple and getProcessTriple', () => {
        expect(llvm.sys.getDefaultTargetTriple()).toBe(llvm.config.LLVM_DEFAULT_TARGET_TRIPLE);
        expect(llvm.sys.getProcessTriple()).toMatch(/^[a-z0-9_]+-[a-z0-9_]+-[a-z0-9_.]+/);
    });

    test('Test llvm.sys.getHostCPUName and getHostCPUFeatures configure a host TargetMachine', () => {
        const cpu = llvm.sys.getHostCPUName();
        const features = llvm.sys.getHostCPUFeatures();
        expect(cpu.length).toBeGreaterThan(0);
        for (const feature of features.split(',').filter((entry) => entry !== '')) {
            expect(feature).toMatch(/^[+-][A-Za-z0-9._-]+$/);
        }
        const triple = llvm.sys.getProcessTriple();
        const target = llvm.TargetRegistry.lookupTarget(triple);
        expect(target).toBeInstanceOf(llvm.Target);
        expect(target!.createTargetMachine(triple, cpu, features)).toBeInstanceOf(llvm.TargetMachine);
    });
});
