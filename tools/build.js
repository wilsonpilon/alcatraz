"use strict";

const fs = require("fs");
const path = require("path");
const { spawnSync } = require("child_process");
const createOpeningTrack = require("./opening_music");

const root = path.resolve(__dirname, "..");
const versionPath = path.join(root, "version.json");
const out = path.join(root, "out");
const builder = path.join(root, "MSXgl", "engine", "script", "js", "build.js");
const converter = path.join(root, "MSXgl", "tools", "MSXtk", "bin", "MSXimg.exe");
const sourceImage = path.join(root, "images", "openscreen.jpg");
const dos = path.join(root, "MSXgl", "projects", "targets", "emul", "dos2");
const dosFiles = ["MSXDOS2.SYS", "COMMAND2.COM"];
const args = process.argv.slice(2);
const current = JSON.parse(fs.readFileSync(versionPath, "utf8"));
let next = { ...current, build: current.build + 1 };

if (args.length) {
    if (args.length !== 3 || args[0] !== "--milestone" || !args[1].trim() || !args[2].trim()) {
        console.error('Uso: build.bat [--milestone "Nome" "Subtitulo"]');
        process.exit(1);
    }
    next = { major: current.major + 1, build: 1, codename: args[1], subtitle: args[2] };
}
if (!fs.existsSync(builder)) {
    console.error("MSXgl nao encontrado. Consulte o README.");
    process.exit(1);
}
for (const name of dosFiles) {
    const source = path.join(dos, name);
    if (!fs.existsSync(source) || !fs.statSync(source).isFile()) {
        console.error(`Arquivo MSX-DOS 2 ausente: ${source}`);
        process.exit(1);
    }
}
fs.mkdirSync(out, { recursive: true });
const fontSource = fs.readFileSync(path.join(root, "MSXgl", "engine", "content",
    "font", "font_mgl_sample6.h"), "utf8");
const fontBody = fontSource.slice(fontSource.indexOf("{"), fontSource.lastIndexOf("}"))
    .replace(/\/\*[\s\S]*?\*\/|\/\/[^\r\n]*/g, "");
const font = (fontBody.match(/0x[0-9a-f]+/gi) || []).map(value => parseInt(value, 16));
if (font.length !== 1540 || font[0] !== 0x88 || font[1] !== 0x68 ||
    font[2] !== 0 || font[3] !== 0xBF) {
    console.error("Formato inesperado da fonte MSXgl.");
    process.exit(1);
}
const asciiFont = [font[0], font[1], 0x20, 0x7E, ...font.slice(4 + 0x20 * 8, 4 + 0x7F * 8)];
fs.writeFileSync(path.join(out, "game_font.h"),
    "// MSXgl sample6 font, Guillaume Blanchard, CC BY-SA; printable ASCII subset.\n" +
    `const unsigned char g_Font_MGL_Sample6[] = { ${asciiFont.map(n => `0x${n.toString(16).padStart(2, "0")}`).join(", ")} };\n`);
const binary = path.join(out, "alcatraz.com");
const screen = path.join(out, "ALCATRAZ.SC5");
const converted = path.join(out, "opening.tmp");
for (const file of [binary, screen, converted]) {
    if (fs.existsSync(file)) fs.unlinkSync(file);
}
const image = spawnSync(converter, [sourceImage, "-mode", "sc5", "-resize", "256", "212",
    "-size", "256", "212", "-num", "1", "1", "-pal", "custom",
    "--palcount", "14",
    "-out", converted, "-format", "bin", "-bload", "-ret0"], { cwd: root, stdio: "inherit" });
if (image.error || image.status !== 0 || !fs.existsSync(converted)) {
    console.error(`Falha na conversao da imagem: ${image.error || image.status}`);
    process.exit(1);
}
const data = fs.readFileSync(converted);
fs.unlinkSync(converted);
const pixelsEnd = 7 + 256 * 212 / 2;
if (data.length !== pixelsEnd + 28 || data[0] !== 0xFE ||
    data[1] !== 0 || data[2] !== 0 || data[3] !== 0xFF || data[4] !== 0x69) {
    console.error("Formato inesperado na saida do MSXimg.");
    process.exit(1);
}
const pixels = data.subarray(7, pixelsEnd);
if (pixels.some(byte => (byte >> 4) === 15 || (byte & 15) === 15)) {
    console.error("A imagem usa a cor reservada para o logotipo.");
    process.exit(1);
}
const colors = Buffer.concat([Buffer.from([0, 0]), data.subarray(pixelsEnd), Buffer.from([0x52, 0x03])]);
function nearestColor(targetRed, targetGreen = targetRed, targetBlue = targetRed) {
    let best = 1, distance = Infinity;
    for (let i = 1; i <= 14; ++i) {
        const red = (colors[i * 2] >> 4) & 7;
        const blue = colors[i * 2] & 7;
        const green = colors[i * 2 + 1] & 7;
        const d = (red - targetRed) ** 2 + (green - targetGreen) ** 2 + (blue - targetBlue) ** 2;
        if (d < distance) { best = i; distance = d; }
    }
    return best;
}
fs.writeFileSync(path.join(out, "opening_palette.h"),
    `static const u8 g_opening_palette[32] = { ${[...colors].map(c => `0x${c.toString(16).padStart(2, "0")}`).join(", ")} };\n` +
    `#define OPENING_BLACK ${nearestColor(0)}\n#define OPENING_WHITE ${nearestColor(7)}\n#define OPENING_GLASS ${nearestColor(5, 6, 7)}\n#define OPENING_ACCENT 15\n`);
fs.writeFileSync(screen, data.subarray(0, pixelsEnd));
const number = `${next.major}.${next.build}`;
fs.writeFileSync(path.join(out, "build_version.h"), `#define ALCATRAZ_VERSION "${number}"\n`);
const route = path.join(out, "ALCATRAZ.DBG");
const generator = spawnSync("python", ["tools/generate_debug_route.py", route],
    { cwd: root, stdio: "inherit" });
if (generator.error || generator.status !== 0 || !fs.existsSync(route)) {
    console.error(`Falha ao gerar a rota de debug: ${generator.error || generator.status}`);
    process.exit(1);
}
const audioDemoEvents = [
    1, 7, 0x3E, 1, 8, 9, 2, 0x30, 0x10,
    ...[[174, 0x80], [146, 0xA0], [130, 0xC0], [116, 0xE0], [103, 0x90], [87, 0xB0]]
        .flatMap(([period, frequency]) => [
            1, 0, period & 0xFF, 1, 1, period >> 8,
            2, 0x10, frequency, 2, 0x20, 0x15, 0, 9
        ]),
    1, 8, 0, 2, 0x20, 0x05, 0, 6, 0xFF
];
if (audioDemoEvents.length + 8 <= 64 || audioDemoEvents.length > 0xFFFF ||
    audioDemoEvents[audioDemoEvents.length - 1] !== 0xFF) {
    console.error("A faixa de teste deve atravessar o buffer do player.");
    process.exit(1);
}
const audioHeader = Buffer.alloc(8);
audioHeader.write("ALCM", 0, "ascii");
audioHeader[4] = 1;
audioHeader[5] = 0;
audioHeader.writeUInt16LE(audioDemoEvents.length, 6);
fs.writeFileSync(path.join(out, "ALCATRAZ.MUS"),
    Buffer.concat([audioHeader, Buffer.from(audioDemoEvents)]));
fs.writeFileSync(path.join(out, "OPENING.MUS"), createOpeningTrack());
const result = spawnSync(process.execPath, [builder], { cwd: root, stdio: "inherit" });
if (result.error || result.status !== 0 || !fs.existsSync(binary)) {
    console.error(`Falha na compilacao: ${result.error || result.status}`);
    process.exit(1);
}
// Diretorio pronto para o DirAsDisk do openMSX (-diska out\disk).
const disk = path.join(out, "disk");
fs.rmSync(disk, { recursive: true, force: true });
fs.mkdirSync(disk, { recursive: true });
for (const name of ["alcatraz.com", "ALCATRAZ.SC5", "ALCATRAZ.DBG", "ALCATRAZ.MUS", "OPENING.MUS"]) {
    const source = path.join(out, name);
    if (fs.existsSync(source))
        fs.copyFileSync(source, path.join(disk, name));
}
for (const name of dosFiles)
    fs.copyFileSync(path.join(dos, name), path.join(disk, name));
fs.writeFileSync(path.join(disk, "AUTOEXEC.BAT"), "ALCATRAZ\r\n");
fs.writeFileSync(versionPath, JSON.stringify(next, null, 2) + "\n");
console.log(`Compilacao ${number}: ${next.codename} - ${next.subtitle}`);
