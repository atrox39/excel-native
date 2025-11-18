const Workbook = require('./index').Workbook;

/** @type {Workbook} */
const wb = new Workbook();
wb.setCell(1, 1, 'Hello, World!');
wb.setCell(2, 1, '42');
wb.setCell(3, 1, '3.14');

wb.save('output.xlsx');
console.log('Excel file "output.xlsx" has been created.');
