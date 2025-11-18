#pragma once
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <cstdint>
#include <stdexcept>
#include <algorithm>

// ===================== CRC32 =====================
class CRC32 {
public:
  static uint32_t compute(const std::string& data) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
      for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int j = 0; j < 8; ++j) {
          if (c & 1)
            c = 0xEDB88320u ^ (c >> 1);
          else
            c >>= 1;
        }
        table[i] = c;
      }
      init = true;
    }

    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char b : data) {
      crc = table[(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
  }
};

// ===================== Simple ZIP Writer =====================
struct ZipEntry {
  std::string name;
  uint32_t crc32;
  uint32_t size;
  uint32_t offset;
};

class SimpleZipWriter {
public:
  explicit SimpleZipWriter(const std::string& path) {
    out.open(path, std::ios::binary);
    if (!out) {
      throw std::runtime_error("No se pudo abrir archivo ZIP para escritura");
    }
  }

  void addFile(const std::string& name, const std::string& data) {
    ZipEntry entry;
    entry.name = name;
    entry.crc32 = CRC32::compute(data);
    entry.size = static_cast<uint32_t>(data.size());
    entry.offset = static_cast<uint32_t>(out.tellp());

    writeLocalHeader(entry);
    out.write(data.data(), data.size());
    entries.push_back(entry);
  }

  void finish() {
    uint32_t centralDirOffset = static_cast<uint32_t>(out.tellp());

    // Central directory
    for (const auto& e : entries) {
      writeCentralHeader(e);
    }

    uint32_t centralDirSize = static_cast<uint32_t>(out.tellp()) - centralDirOffset;

    // End of central directory
    writeEndOfCentralDirectory(entries.size(), centralDirSize, centralDirOffset);

    out.flush();
    out.close();
  }

private:
  std::ofstream out;
  std::vector<ZipEntry> entries;

  void writeUint16(uint16_t v) {
    out.put(static_cast<char>(v & 0xFF));
    out.put(static_cast<char>((v >> 8) & 0xFF));
  }

  void writeUint32(uint32_t v) {
    out.put(static_cast<char>(v & 0xFF));
    out.put(static_cast<char>((v >> 8) & 0xFF));
    out.put(static_cast<char>((v >> 16) & 0xFF));
    out.put(static_cast<char>((v >> 24) & 0xFF));
  }

  void writeLocalHeader(const ZipEntry& e) {
    // Local file header signature
    writeUint32(0x04034b50);
    // version needed to extract
    writeUint16(20);
    // general purpose bit flag
    writeUint16(0);
    // compression method (0 = stored)
    writeUint16(0);
    // last mod file time/date (0)
    writeUint16(0);
    writeUint16(0);
    // crc32
    writeUint32(e.crc32);
    // compressed size
    writeUint32(e.size);
    // uncompressed size
    writeUint32(e.size);
    // file name length
    writeUint16(static_cast<uint16_t>(e.name.size()));
    // extra field length
    writeUint16(0);
    // file name
    out.write(e.name.data(), e.name.size());
  }

  void writeCentralHeader(const ZipEntry& e) {
    // central file header signature
    writeUint32(0x02014b50);
    // version made by
    writeUint16(20);
    // version needed to extract
    writeUint16(20);
    // general purpose bit flag
    writeUint16(0);
    // compression method
    writeUint16(0);
    // last mod file time/date
    writeUint16(0);
    writeUint16(0);
    // crc32
    writeUint32(e.crc32);
    // compressed size
    writeUint32(e.size);
    // uncompressed size
    writeUint32(e.size);
    // file name length
    writeUint16(static_cast<uint16_t>(e.name.size()));
    // extra field length
    writeUint16(0);
    // file comment length
    writeUint16(0);
    // disk number start
    writeUint16(0);
    // internal file attributes
    writeUint16(0);
    // external file attributes
    writeUint32(0);
    // relative offset of local header
    writeUint32(e.offset);
    // file name
    out.write(e.name.data(), e.name.size());
  }

  void writeEndOfCentralDirectory(uint16_t numEntries, uint32_t size, uint32_t offset) {
    // end of central dir signature
    writeUint32(0x06054b50);
    // number of this disk
    writeUint16(0);
    // number of the disk with the start of the central directory
    writeUint16(0);
    // total number of entries in the central dir on this disk
    writeUint16(numEntries);
    // total number of entries in the central dir
    writeUint16(numEntries);
    // size of the central directory
    writeUint32(size);
    // offset of start of central directory
    writeUint32(offset);
    // ZIP file comment length
    writeUint16(0);
  }
};

// ===================== Workbook (muy simple) =====================
//
// Un solo libro con una hoja "Sheet1"
// Solo cadenas, usando inlineStr en el XML
class Workbook {
public:
  // row, col -> value (1-based)
  void setCell(int row, int col, const std::string& value) {
    if (row <= 0 || col <= 0) {
      throw std::runtime_error("Fila y columna deben ser >= 1");
    }
    data[row][col] = value;
  }

  void toXlsx(const std::string& path) {
    SimpleZipWriter zip(path);

    // 1) [Content_Types].xml
    zip.addFile("[Content_Types].xml", makeContentTypes());

    // 2) _rels/.rels
    zip.addFile("_rels/.rels", makeRootRels());

    // 3) xl/workbook.xml
    zip.addFile("xl/workbook.xml", makeWorkbookXml());

    // 4) xl/_rels/workbook.xml.rels
    zip.addFile("xl/_rels/workbook.xml.rels", makeWorkbookRels());

    // 5) xl/worksheets/sheet1.xml
    zip.addFile("xl/worksheets/sheet1.xml", makeSheetXml());

    // Cierra el ZIP
    zip.finish();
  }

private:
  // data[row][col] = value
  std::map<int, std::map<int, std::string>> data;

  static std::string makeContentTypes() {
    return R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="xml" ContentType="application/xml"/>
  <Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>
  <Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>
</Types>
)";
  }

  static std::string makeRootRels() {
    return R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/>
</Relationships>
)";
  }

  static std::string makeWorkbookXml() {
    return R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"
          xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">
  <sheets>
    <sheet name="Sheet1" sheetId="1" r:id="rId1"/>
  </sheets>
</workbook>
)";
  }

  static std::string makeWorkbookRels() {
    return R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/>
</Relationships>
)";
  }

  static std::string colToName(int col) {
    // 1 -> A, 2 -> B, ..., 26 -> Z, 27 -> AA, etc.
    std::string name;
    while (col > 0) {
      int rem = (col - 1) % 26;
      name.insert(name.begin(), 'A' + rem);
      col = (col - 1) / 26;
    }
    return name;
  }

  std::string makeSheetXml() {
    std::string xml;
    xml += R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)";
    xml += R"(<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">)";
    xml += "<sheetData>";

    if (!data.empty()) {
      int minRow = data.begin()->first;
      int maxRow = data.rbegin()->first;

      for (int r = minRow; r <= maxRow; ++r) {
        auto itRow = data.find(r);
        if (itRow == data.end()) continue;

        xml += "<row r=\"" + std::to_string(r) + "\">";

        const auto& cols = itRow->second;
        for (const auto& [col, value] : cols) {
          std::string cellRef = colToName(col) + std::to_string(r);
          xml += "<c r=\"" + cellRef + "\" t=\"str\">";
          xml += "<v>";

          // Escape mínimo para &, <, >
          xml += escapeXml(value);

          xml += "</v></c>";
        }

        xml += "</row>";
      }
    }

    xml += "</sheetData></worksheet>";
    return xml;
  }

  static std::string escapeXml(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
      switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;";  break;
        case '>': out += "&gt;";  break;
        case '"': out += "&quot;";break;
        case '\'':out += "&apos;";break;
        default:  out += c;      break;
      }
    }
    return out;
  }
};
