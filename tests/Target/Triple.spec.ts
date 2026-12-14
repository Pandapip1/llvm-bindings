import llvm from '../..';

describe('Test llvm.Triple', () => {
    test.each([
        ['x86_64-unknown-linux-gnu', 'x86_64', 'unknown', 'linux', 'gnu', 'elf', { elf: true, linux: true }],
        ['aarch64-unknown-linux-gnu', 'aarch64', 'unknown', 'linux', 'gnu', 'elf', { elf: true, linux: true }],
        ['x86_64-pc-windows-msvc', 'x86_64', 'pc', 'windows', 'msvc', 'coff', { coff: true, windows: true }],
        ['arm64-apple-macosx15.0.0', 'aarch64', 'apple', 'macosx', 'unknown', 'macho', { macho: true, darwin: true }],
        ['wasm32-unknown-wasi', 'wasm32', 'unknown', 'wasi', 'unknown', 'wasm', { wasm: true }],
    ])('parses %s; getters return Triple::get<Component>TypeName(get<Component>())', (text, arch, vendor, os, environment, objectFormat, flags: { elf?: boolean; macho?: boolean; coff?: boolean; wasm?: boolean; linux?: boolean; windows?: boolean; darwin?: boolean }) => {
        const triple = new llvm.Triple(text);
        expect(triple.str()).toBe(text);
        expect(triple.getArch()).toBe(arch);
        expect(triple.getVendor()).toBe(vendor);
        expect(triple.getOS()).toBe(os);
        expect(triple.getEnvironment()).toBe(environment);
        expect(triple.getObjectFormat()).toBe(objectFormat);
        expect(triple.isOSBinFormatELF()).toBe(flags.elf === true);
        expect(triple.isOSBinFormatMachO()).toBe(flags.macho === true);
        expect(triple.isOSBinFormatCOFF()).toBe(flags.coff === true);
        expect(triple.isOSBinFormatWasm()).toBe(flags.wasm === true);
        expect(triple.isOSLinux()).toBe(flags.linux === true);
        expect(triple.isOSWindows()).toBe(flags.windows === true);
        expect(triple.isOSDarwin()).toBe(flags.darwin === true);
        expect(triple.isArch64Bit()).toBe(arch !== 'wasm32');
    });

    test('normalize fills in missing components', () => {
        expect(llvm.Triple.normalize('x86_64-linux-gnu')).toBe('x86_64-unknown-linux-gnu');
        expect(llvm.Triple.normalize('x86_64-pc-windows-msvc')).toBe('x86_64-pc-windows-msvc');
    });

    test('wrong arguments throw', () => {
        expect(() => new (llvm.Triple as any)()).toThrow('Triple.constructor needs to be called with');
        expect(() => (llvm.Triple as any).normalize(1)).toThrow('Triple.normalize needs to be called with');
    });
});
