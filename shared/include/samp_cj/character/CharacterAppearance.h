
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace samp_cj::character
{

    enum class ComponentSlot : std::uint8_t
    {
        Torso = 0,
        Head = 1,
        Legs = 2,
        Shoes = 3,

        Tattoo4 = 4,
        Tattoo5 = 5,
        Tattoo6 = 6,
        Tattoo7 = 7,
        Tattoo8 = 8,
        Tattoo9 = 9,
        Tattoo10 = 10,
        Tattoo11 = 11,
        Tattoo12 = 12,

        Necklace = 13,
        Watch = 14,
        Glasses = 15,
        Hat = 16,
        Extra = 17,

        Count = 18
    };

    constexpr std::size_t kComponentCount = static_cast<std::size_t>(ComponentSlot::Count);

    struct ComponentItem
    {
        std::string textureName;
        std::string modelName;

        bool IsEquipped() const
        {
            return !textureName.empty() && !modelName.empty();
        }

        void Clear()
        {
            textureName.clear();
            modelName.clear();
        }

        void Set(std::string texture, std::string model)
        {
            textureName = std::move(texture);
            modelName = std::move(model);
        }
    };

    struct CharacterAppearance
    {
        std::array<ComponentItem, kComponentCount> components{};

        static CharacterAppearance DefaultCJ()
        {
            CharacterAppearance appearance;
            appearance.Get(ComponentSlot::Torso).Set("vest", "vest");
            appearance.Get(ComponentSlot::Head).Set("player_face", "head");
            appearance.Get(ComponentSlot::Legs).Set("jeansdenim", "jeans");
            appearance.Get(ComponentSlot::Shoes).Set("sneakerbincblk", "sneaker");
            return appearance;
        }

        ComponentItem &Get(ComponentSlot slot)
        {
            return components[static_cast<std::size_t>(slot)];
        }

        const ComponentItem &Get(ComponentSlot slot) const
        {
            return components[static_cast<std::size_t>(slot)];
        }

        void ClearAll()
        {
            for (ComponentItem &item : components)
            {
                item.Clear();
            }
        }
    };
}