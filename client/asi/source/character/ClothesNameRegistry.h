#pragma once

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_set>

#include <Windows.h>

#include <CKeyGen.h>

namespace samp_cj::client
{
    // Builds the set of texture and model name hashes present in the
    // installed game files: VER2 archives player.img and gta3.img in models\,
    // plus any loose .txd/.dff in models\. Scanned once at startup on the
    // local machine, so user-installed custom assets are included.
    class ClothesNameRegistry
    {
        public:
        bool Scan(const std::string& gameDir)
        {
            m_textureHashes.clear();
            m_modelHashes.clear();

            const std::string modelsDir = gameDir + "\\models\\";
            ScanImgArchive(modelsDir + "player.img");
            ScanImgArchive(modelsDir + "gta3.img");
            ScanLooseFiles(modelsDir);
            return !m_textureHashes.empty();
        }

        bool IsTextureKnown(unsigned int hash) const
        {
            return m_textureHashes.find(hash) != m_textureHashes.end();
        }

        bool IsModelKnown(unsigned int hash) const
        {
            return m_modelHashes.find(hash) != m_modelHashes.end();
        }

        private:
        std::unordered_set<unsigned int> m_textureHashes;
        std::unordered_set<unsigned int> m_modelHashes;

        static unsigned int NameHash(const std::string& name)
        {
            return CKeyGen::GetUppercaseKey(name.c_str());
        }

        void AddEntry(const std::string& fileName)
        {
            const auto dot = fileName.find_last_of('.');
            if (dot == std::string::npos) return;

            std::string base = fileName.substr(0, dot);
            std::string ext = fileName.substr(dot + 1);
            for (auto& c : base) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (ext == "txd") m_textureHashes.insert(NameHash(base));
            else if (ext == "dff") m_modelHashes.insert(NameHash(base));
        }

        void ScanImgArchive(const std::string& path)
        {
            FILE* file = nullptr;
            if (fopen_s(&file, path.c_str(), "rb") != 0 || !file) return;

            char magic[4]{};
            std::uint32_t count = 0;
            const bool header = std::fread(magic, 1, 4, file) == 4 &&
                std::memcmp(magic, "VER2", 4) == 0 &&
                std::fread(&count, sizeof(count), 1, file) == 1;

            if (header)
            {
                for (std::uint32_t i = 0; i < count; ++i)
                {
                    std::uint8_t entry[32]{};
                    if (std::fread(entry, 1, sizeof(entry), file) != sizeof(entry)) break;

                    char name[25]{};
                    std::memcpy(name, entry + 8, 24);
                    AddEntry(std::string(name));
                }
            }

            std::fclose(file);
        }

        void ScanLooseFiles(const std::string& modelsDir)
        {
            WIN32_FIND_DATAA data{};
            HANDLE find = FindFirstFileA((modelsDir + "*").c_str(), &data);
            if (find == INVALID_HANDLE_VALUE) return;

            do
            {
                if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                AddEntry(data.cFileName);
            } while (FindNextFileA(find, &data));

            FindClose(find);
        }
    };
}
