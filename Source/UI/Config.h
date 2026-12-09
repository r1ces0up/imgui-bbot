// Source/UI/Config.h

#pragma once

#include <string>
#include <vector>

namespace UI {
    class Library;

    namespace Config {
        bool New(const Library& Lib, const std::string& Name);
        bool Save(const Library& Lib, const std::string& Name);
        bool Load(Library& Lib, const std::string& Name);
        bool Delete(const std::string& Name);
        void Reset(Library& Lib);
        std::vector<std::string> List();
        bool SetAutoload(const std::string& Name);
        std::string GetAutoload();
        bool LoadAutoload(Library& Lib);
    }
}
