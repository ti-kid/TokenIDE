#pragma once
#include <string>
#include <vector>

namespace tokenide {

/// A file entry in a project
struct ProjectFile {
    std::string path;        // File path (relative to project)
    std::string on_calc_name; // Name on calculator (8 chars max)
    bool archived = false;    // Whether to mark as archived
    bool locked = false;      // Whether to mark as locked (programs only)
};

/// A section in a project (RAM or Archive)
struct ProjectSection {
    std::string name;                   // "RAM" or "Archive"
    std::vector<ProjectFile> programs;
    std::vector<ProjectFile> appvars;
};

/// Project file management. A project groups multiple TI-BASIC source files
/// together for building.
class Project {
public:
    Project();

    /// Load project from XML file
    bool load(const std::string& path);

    /// Save project to XML file
    bool save(const std::string& path) const;

    // Accessors
    const std::string& name() const { return name_; }
    void set_name(const std::string& n) { name_ = n; }

    const std::string& token_file() const { return token_file_; }
    void set_token_file(const std::string& f) { token_file_ = f; }

    std::vector<ProjectSection>& sections() { return sections_; }
    const std::vector<ProjectSection>& sections() const { return sections_; }

    /// Add a file to the project
    void add_program(const std::string& section, const ProjectFile& file);
    void add_appvar(const std::string& section, const ProjectFile& file);

    /// Get all files (programs + appvars from all sections)
    std::vector<const ProjectFile*> all_files() const;

    /// Get the project directory
    const std::string& directory() const { return directory_; }

private:
    std::string name_;
    std::string token_file_;
    std::string directory_;
    std::vector<ProjectSection> sections_;
};

} // namespace tokenide
