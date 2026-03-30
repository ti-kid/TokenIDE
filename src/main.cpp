#include "tokenide/token_data.h"
#include "tokenide/prog8x.h"
#include "tokenide/pic8x.h"
#include "tokenide/real_list.h"
#include "tokenide/preprocessor.h"
#include "tokenide/sprite.h"
#include "tokenide/project.h"
#include "tokenide/hex_helper.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;
using namespace tokenide;

static void print_usage(const char* prog) {
    std::cout << "TokenIDE - TI Calculator Token IDE (C++ rewrite)\n"
              << "Usage: " << prog << " <command> [options]\n\n"
              << "Commands:\n"
              << "  tokenize   <token-xml> <source-file> <output-file>  Tokenize source to calc binary\n"
              << "  detokenize <token-xml> <binary-file>                Detokenize calc binary to text\n"
              << "  info       <binary-file>                            Show info about a calc binary\n"
              << "  preprocess <source-file>                            Run preprocessor on source\n"
              << "  sprite     <hex-string> <width> <height>            Display a hex sprite as ASCII\n"
              << "  tokens     <token-xml>                              List all tokens from XML\n"
              << "  project    <project-xml>                            Show project info\n"
              << "  help                                                Show this help\n\n"
              << "Options:\n"
              << "  --calc <type>     Calculator type: 83plus, 83, 82, 73, 85 (default: 83plus)\n"
              << "  --name <name>     On-calculator variable name (default: PROGRAM)\n"
              << "  --locked          Mark program as edit-locked\n"
              << "  --archived        Mark variable as archived\n"
              << "  -D<name>[=value]  Define a preprocessor macro\n"
              << std::endl;
}

static CalcType parse_calc_type(const std::string& s) {
    if (s == "83plus" || s == "84plus" || s == "83+" || s == "84+") return CalcType::TI83Plus;
    if (s == "83") return CalcType::TI83;
    if (s == "82") return CalcType::TI82;
    if (s == "73") return CalcType::TI73;
    if (s == "85") return CalcType::TI85;
    if (s == "86") return CalcType::TI86;
    std::cerr << "Unknown calc type: " << s << ", defaulting to TI-83+" << std::endl;
    return CalcType::TI83Plus;
}

/// Map our CalcType to binpac8x.py's -2/-3/-5/-6/-x flag
static std::string calc_to_binpac_flag(CalcType calc) {
    switch (calc) {
    case CalcType::TI82: return "-2";
    case CalcType::TI83: return "-3";
    case CalcType::TI85: return "-5";
    case CalcType::TI86: return "-6";
    default:             return "-x"; // TI-83+/84+ (default)
    }
}

/// Find binpac8x.py relative to the executable or in PATH
static std::string find_binpac8x(const char* argv0) {
    // Try next to the executable
    fs::path exe_dir = fs::path(argv0).parent_path();
    if (exe_dir.empty()) exe_dir = ".";
    fs::path candidate = exe_dir / "binpac8x.py";
    if (fs::exists(candidate)) return candidate.string();
    // Try current directory
    if (fs::exists("binpac8x.py")) return "binpac8x.py";
    return "binpac8x.py"; // fallback, hope it's in PATH
}

static std::string read_text_file(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        std::cerr << "Cannot open: " << path << std::endl;
        return "";
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static int cmd_tokenize(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "Usage: tokenize <token-xml> <source-file> <output-file> [options]" << std::endl;
        return 1;
    }

    std::string token_xml = argv[2];
    std::string source_file = argv[3];
    std::string output_file = argv[4];

    // Parse options
    CalcType calc = CalcType::TI83Plus;
    std::string var_name = "PROGRAM";
    bool locked = false;
    bool archived = false;
    Preprocessor preproc;

    for (int i = 5; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--calc" && i + 1 < argc) {
            calc = parse_calc_type(argv[++i]);
        } else if (arg == "--name" && i + 1 < argc) {
            var_name = argv[++i];
        } else if (arg == "--locked") {
            locked = true;
        } else if (arg == "--archived") {
            archived = true;
        } else if (arg.substr(0, 2) == "-D") {
            std::string def = arg.substr(2);
            auto eq = def.find('=');
            if (eq != std::string::npos) {
                preproc.define(def.substr(0, eq), def.substr(eq + 1));
            } else {
                preproc.define(def);
            }
        }
    }

    // Load token definitions
    TokenData tokens;
    if (!tokens.load(token_xml)) {
        std::cerr << "Failed to load token definitions" << std::endl;
        return 1;
    }

    // Read and preprocess source
    std::string source = read_text_file(source_file);
    if (source.empty() && fs::file_size(source_file) > 0) return 1;
    source = preproc.process(source);

    // Report preprocessor errors
    for (const auto& err : preproc.errors()) {
        std::cerr << "Preprocessor error (line " << err.line << "): " << err.message << std::endl;
    }

    // Tokenize source to bytes
    auto result = tokens.tokenize(source);
    if (!result.success) {
        std::cerr << "Tokenization failed: " << result.error << std::endl;
        return 1;
    }

    auto& bin_data = result.bytes;

    // If output is .bin, just write raw bytes
    if (output_file.size() >= 4 &&
        output_file.substr(output_file.size() - 4) == ".bin") {
        std::ofstream f(output_file, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bin_data.data()), bin_data.size());
        std::cout << "Tokenized " << source_file << " -> " << output_file
                  << " (" << bin_data.size() << " bytes, raw bin)" << std::endl;
        return 0;
    }

    // Otherwise, write a temp .bin and use binpac8x.py to produce the .8xp/.82p/etc.
    std::string tmp_bin = output_file + ".tmp.bin";
    {
        std::ofstream f(tmp_bin, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bin_data.data()), bin_data.size());
    }

    std::string binpac = find_binpac8x(argv[0]);
    std::string flag = calc_to_binpac_flag(calc);
    std::string cmd = "python3 " + binpac
        + " " + flag
        + " -O " + var_name
        + " " + tmp_bin
        + " " + output_file;

    std::cout << "Running: " << cmd << std::endl;
    int rc = std::system(cmd.c_str());
    // Clean up temp file
    fs::remove(tmp_bin);

    if (rc != 0) {
        std::cerr << "binpac8x.py failed (exit code " << rc << ")" << std::endl;
        return 1;
    }

    std::cout << "Tokenized " << source_file << " -> " << output_file
              << " (" << bin_data.size() << " token bytes)" << std::endl;
    return 0;
}

static int cmd_detokenize(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: detokenize <token-xml> <binary-file>" << std::endl;
        return 1;
    }

    std::string token_xml = argv[2];
    std::string binary_file = argv[3];

    TokenData tokens;
    if (!tokens.load(token_xml)) return 1;

    Prog8x prog;
    if (!prog.read_file(binary_file)) {
        std::cerr << "Failed to read: " << binary_file << std::endl;
        return 1;
    }

    std::string text = prog.detokenize_with(tokens);
    std::cout << text << std::endl;
    return 0;
}

static int cmd_info(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: info <binary-file>" << std::endl;
        return 1;
    }

    Var8x var;
    if (!var.read_file(argv[2])) {
        std::cerr << "Failed to read: " << argv[2] << std::endl;
        return 1;
    }

    const char* calc_names[] = {"TI-83+/84+", "TI-83", "TI-82", "TI-73", "TI-85", "TI-86", "Unknown"};
    int ci = static_cast<int>(var.calc_type());
    if (ci < 0 || ci > 6) ci = 6;

    std::cout << "File:       " << argv[2] << "\n"
              << "Calculator: " << calc_names[ci] << "\n"
              << "Name:       " << var.name() << "\n"
              << "Type:       0x" << hex::byte_to_hex(static_cast<uint8_t>(var.var_type())) << "\n"
              << "Comment:    " << var.comment() << "\n"
              << "Archived:   " << (var.archived() ? "Yes" : "No") << "\n"
              << "Data size:  " << var.data_size() << " bytes\n";

    // If it's a program, check for ASM header
    if (var.var_type() == VarType::Program || var.var_type() == VarType::ProtectedProg) {
        auto& data = var.data();
        bool is_asm = data.size() >= 2 && data[0] == 0xBB && data[1] == 0x6D;
        std::cout << "Assembly:   " << (is_asm ? "Yes" : "No") << "\n"
                  << "Locked:     " << (var.var_type() == VarType::ProtectedProg ? "Yes" : "No") << "\n";
    }

    // Show hex dump of first 64 bytes
    std::cout << "\nData (first 64 bytes):\n";
    size_t dump_len = std::min(var.data_size(), size_t(64));
    for (size_t i = 0; i < dump_len; ++i) {
        if (i % 16 == 0 && i > 0) std::cout << "\n";
        std::cout << hex::byte_to_hex(var.data()[i]) << " ";
    }
    std::cout << std::endl;
    return 0;
}

static int cmd_preprocess(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: preprocess <source-file> [-D<name>[=value] ...]" << std::endl;
        return 1;
    }

    Preprocessor preproc;
    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.substr(0, 2) == "-D") {
            std::string def = arg.substr(2);
            auto eq = def.find('=');
            if (eq != std::string::npos) {
                preproc.define(def.substr(0, eq), def.substr(eq + 1));
            } else {
                preproc.define(def);
            }
        }
    }

    std::string source = read_text_file(argv[2]);
    std::string result = preproc.process(source);

    for (const auto& err : preproc.errors()) {
        std::cerr << "Error (line " << err.line << "): " << err.message << std::endl;
    }

    std::cout << result << std::endl;
    return 0;
}

static int cmd_sprite(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "Usage: sprite <hex-string> <width> <height>" << std::endl;
        return 1;
    }

    int width = std::stoi(argv[3]);
    int height = std::stoi(argv[4]);

    Sprite spr(width, height, 1);
    spr.from_hex_string(argv[2], width, height);

    // ASCII art output
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::cout << (spr.get_pixel(x, y) ? "##" : "..");
        }
        std::cout << "\n";
    }
    return 0;
}

static int cmd_tokens(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: tokens <token-xml>" << std::endl;
        return 1;
    }

    TokenData tokens;
    if (!tokens.load(argv[2])) return 1;

    std::cout << "Groups:" << std::endl;
    for (const auto& g : tokens.groups()) {
        std::cout << "  " << g.name;
        if (!g.comment.empty()) std::cout << " - " << g.comment;
        std::cout << "\n";
    }

    std::cout << "\nStyles:" << std::endl;
    for (const auto& [name, style] : tokens.styles()) {
        std::cout << "  " << name
                  << " (fg=#" << hex::to_hex(reinterpret_cast<const uint8_t*>(&style.foreground) + 1, 3)
                  << ", bold=" << (style.bold ? "yes" : "no") << ")\n";
    }

    std::cout << "\nTokens:" << std::endl;
    // Walk the token tree
    std::function<void(const std::map<uint8_t, std::shared_ptr<TokenEntry>>&, int)> print_tokens;
    print_tokens = [&](const std::map<uint8_t, std::shared_ptr<TokenEntry>>& tree, int depth) {
        for (const auto& [byte_val, entry] : tree) {
            std::string indent(depth * 2, ' ');
            std::cout << indent << "$" << hex::byte_to_hex(byte_val);
            if (!entry->name.empty()) {
                std::cout << " = \"" << entry->name << "\"";
                if (!entry->group.empty()) std::cout << " [" << entry->group << "]";
            }
            std::cout << "\n";
            if (!entry->children.empty()) {
                print_tokens(entry->children, depth + 1);
            }
        }
    };
    print_tokens(tokens.tokens(), 1);

    return 0;
}

static int cmd_project(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: project <project-xml>" << std::endl;
        return 1;
    }

    Project proj;
    if (!proj.load(argv[2])) return 1;

    std::cout << "Project: " << proj.name() << "\n"
              << "Token file: " << proj.token_file() << "\n\n";

    for (const auto& sec : proj.sections()) {
        std::cout << sec.name << ":\n";
        for (const auto& f : sec.programs) {
            std::cout << "  [Program] " << f.path
                      << " -> " << f.on_calc_name
                      << (f.archived ? " (archived)" : "")
                      << (f.locked ? " (locked)" : "") << "\n";
        }
        for (const auto& f : sec.appvars) {
            std::cout << "  [AppVar]  " << f.path
                      << " -> " << f.on_calc_name
                      << (f.archived ? " (archived)" : "") << "\n";
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }

    std::string cmd = argv[1];

    if (cmd == "tokenize")   return cmd_tokenize(argc, argv);
    if (cmd == "detokenize") return cmd_detokenize(argc, argv);
    if (cmd == "info")       return cmd_info(argc, argv);
    if (cmd == "preprocess") return cmd_preprocess(argc, argv);
    if (cmd == "sprite")     return cmd_sprite(argc, argv);
    if (cmd == "tokens")     return cmd_tokens(argc, argv);
    if (cmd == "project")    return cmd_project(argc, argv);
    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        print_usage(argv[0]);
        return 0;
    }

    std::cerr << "Unknown command: " << cmd << std::endl;
    print_usage(argv[0]);
    return 1;
}
