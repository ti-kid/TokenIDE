#include "tokenide/project.h"
#include <pugixml.hpp>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace tokenide {

Project::Project() {
    // Default sections
    sections_.push_back({"RAM", {}, {}});
    sections_.push_back({"Archive", {}, {}});
}

bool Project::load(const std::string& path) {
    directory_ = fs::path(path).parent_path().string();
    if (directory_.empty()) directory_ = ".";

    pugi::xml_document doc;
    auto result = doc.load_file(path.c_str());
    if (!result) {
        std::cerr << "Failed to load project: " << result.description() << std::endl;
        return false;
    }

    auto root = doc.child("TokensProject");
    if (!root) {
        std::cerr << "Invalid project file: no TokensProject root" << std::endl;
        return false;
    }

    name_ = root.attribute("name").as_string("Untitled");
    token_file_ = root.attribute("tokenFile").as_string();

    sections_.clear();
    for (auto section : root.children("Section")) {
        ProjectSection sec;
        sec.name = section.attribute("name").as_string();

        for (auto prog : section.children("Program")) {
            ProjectFile f;
            f.path = prog.attribute("path").as_string();
            f.on_calc_name = prog.attribute("onCalcName").as_string();
            f.archived = prog.attribute("archived").as_bool(false);
            f.locked = prog.attribute("locked").as_bool(false);
            sec.programs.push_back(std::move(f));
        }

        for (auto av : section.children("AppVar")) {
            ProjectFile f;
            f.path = av.attribute("path").as_string();
            f.on_calc_name = av.attribute("onCalcName").as_string();
            f.archived = av.attribute("archived").as_bool(false);
            sec.appvars.push_back(std::move(f));
        }

        sections_.push_back(std::move(sec));
    }

    return true;
}

bool Project::save(const std::string& path) const {
    pugi::xml_document doc;
    auto root = doc.append_child("TokensProject");
    root.append_attribute("name") = name_.c_str();
    root.append_attribute("tokenFile") = token_file_.c_str();

    for (const auto& sec : sections_) {
        auto section = root.append_child("Section");
        section.append_attribute("name") = sec.name.c_str();

        for (const auto& prog : sec.programs) {
            auto node = section.append_child("Program");
            node.append_attribute("path") = prog.path.c_str();
            node.append_attribute("onCalcName") = prog.on_calc_name.c_str();
            if (prog.archived) node.append_attribute("archived") = true;
            if (prog.locked) node.append_attribute("locked") = true;
        }

        for (const auto& av : sec.appvars) {
            auto node = section.append_child("AppVar");
            node.append_attribute("path") = av.path.c_str();
            node.append_attribute("onCalcName") = av.on_calc_name.c_str();
            if (av.archived) node.append_attribute("archived") = true;
        }
    }

    return doc.save_file(path.c_str());
}

void Project::add_program(const std::string& section_name, const ProjectFile& file) {
    for (auto& sec : sections_) {
        if (sec.name == section_name) {
            sec.programs.push_back(file);
            return;
        }
    }
    // Create section if it doesn't exist
    ProjectSection sec;
    sec.name = section_name;
    sec.programs.push_back(file);
    sections_.push_back(std::move(sec));
}

void Project::add_appvar(const std::string& section_name, const ProjectFile& file) {
    for (auto& sec : sections_) {
        if (sec.name == section_name) {
            sec.appvars.push_back(file);
            return;
        }
    }
    ProjectSection sec;
    sec.name = section_name;
    sec.appvars.push_back(file);
    sections_.push_back(std::move(sec));
}

std::vector<const ProjectFile*> Project::all_files() const {
    std::vector<const ProjectFile*> result;
    for (const auto& sec : sections_) {
        for (const auto& f : sec.programs) result.push_back(&f);
        for (const auto& f : sec.appvars) result.push_back(&f);
    }
    return result;
}

} // namespace tokenide
