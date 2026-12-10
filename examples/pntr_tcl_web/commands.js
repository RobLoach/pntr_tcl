/**
 * Prints the command reference as JSON, from the "## Commands" table of the README, so the sandbox's never drifts from it.
 *
 *     node commands.js ../../README.md > dist/commands.json
 */
const fs = require("fs");

const readme = fs.readFileSync(process.argv[2], "utf8");
const section = readme.split(/^## Commands\s*$/m)[1].split(/^## /m)[0];

// The rows of the table, past its header and divider, as [command, description], in markdown.
const commands = section.split("\n")
    .filter((line) => line.startsWith("| `"))
    .map((line) => line.slice(1, -1).split("|").map((cell) => cell.trim()));

// The colors, up to the list of their names.
const colors = (section.match(/^Colors are .*?blank\./m) || [""])[0];

if (commands.length === 0 || !colors) {
    throw new Error("No commands or colors found in " + process.argv[2]);
}
process.stdout.write(JSON.stringify({ commands, colors }) + "\n");
