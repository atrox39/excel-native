const native = require('./build/Release/addon.node');

/**
 * @typedef Workbook
 * @property {function(): void} constructor - Creates a new Workbook instance.
 * @property {function(number, number, string): void} setCell - Sets the value of a cell at the specified row and column.
 * @property {function(string): void} save - Saves the workbook to a file with the given filename.
 */

/**
 * @type {Workbook}
 */
const Workbook = native.Workbook;

module.exports = {
  Workbook,
};
