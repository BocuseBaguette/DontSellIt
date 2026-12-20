#include "CraftingStars.h"

#include "CraftingRows.h"

namespace CraftingStars
{
	namespace
	{
		// Class of the rows in SkyUI and its derivatives. Its formatName function writes the name of the
		// item, then places the icons that follow it. There is no favorite icon, unlike in the item menus.
		constexpr auto ROW_PROTOTYPE = "_global.CraftingListEntry.prototype";
		constexpr auto FORMAT_NAME = "formatName";

		// Added to the interface, in memory only
		constexpr auto ORIGINAL_FORMAT_NAME = "dontSellItFormatName";
		constexpr auto STAR_CLIP = "dontSellItStar";
		constexpr auto READY_FLAG = "_global.dontSellItReady";

		// Favorite icon of the inventory and barter menus: outline, color and scale of the "show" frame of
		// favoriteIcon in skyui/inventorylists.swf. The crafting menu cannot load a symbol from that file, so
		// the same shape is drawn again.
		struct Segment
		{
			double controlX;  // Same as the end of the segment for a straight line
			double controlY;
			double x;
			double y;
		};

		constexpr double START_X = 13.95;
		constexpr double START_Y = 5.35;
		constexpr std::array OUTLINE{
			Segment{ 13.95, 5.2, 13.7, 5.2 },
			Segment{ 8.75, 5.2, 8.75, 5.2 },
			Segment{ 7.25, 0.5, 7.25, 0.5 },
			Segment{ 7.2, 0.3, 7.0, 0.3 },
			Segment{ 6.75, 0.3, 6.7, 0.5 },
			Segment{ 5.2, 5.2, 5.2, 5.2 },
			Segment{ 0.25, 5.2, 0.25, 5.2 },
			Segment{ 0.0, 5.35, 0.0, 5.35 },
			Segment{ 0.1, 5.65, 0.1, 5.65 },
			Segment{ 4.1, 8.6, 4.1, 8.6 },
			Segment{ 2.55, 13.3, 2.55, 13.3 },
			Segment{ 2.45, 13.5, 2.65, 13.6 },
			Segment{ 2.95, 13.6, 2.95, 13.6 },
			Segment{ 6.95, 10.7, 6.95, 10.7 },
			Segment{ 11.0, 13.6, 11.0, 13.6 },
			Segment{ 11.15, 13.65, 11.15, 13.65 },
			Segment{ 11.3, 13.6, 11.3, 13.6 },
			Segment{ 11.4, 13.3, 11.4, 13.3 },
			Segment{ 9.85, 8.6, 9.85, 8.6 },
			Segment{ 13.85, 5.65, 13.85, 5.65 },
			Segment{ 13.95, 5.35, 13.95, 5.35 }
		};
		constexpr double COLOR = 0xFFFF66;
		constexpr double SCALE_X = 1.43368530273438;
		constexpr double SCALE_Y = 1.43070983886719;
		constexpr double CLIP_SIZE = 20.0;  // Size of the icon before the row resizes it

		// Placement of the icons in the rows of SkyUI, relative to the height of the row
		constexpr double ICON_SIZE = 0.5;
		constexpr double ICON_TOP = 0.25;
		constexpr double ICON_SPACING = 1.25;  // Relative to the icon
		constexpr double NAME_MARGIN = 5.0;

		double GetNumber(const RE::GFxValue& a_object, const char* a_name)
		{
			RE::GFxValue value;
			return a_object.GetMember(a_name, std::addressof(value)) && value.IsNumber() ? value.GetNumber() : 0.0;
		}

		bool IsTrue(const RE::GFxValue& a_object, const char* a_name)
		{
			RE::GFxValue value;
			return a_object.GetMember(a_name, std::addressof(value)) && value.IsBool() && value.GetBool();
		}

		// Only on the player's own items. A star on a recipe would look like the item to create is in favorites
		bool HasStar(const RE::GFxValue& a_entry)
		{
			const auto menu = RE::UI::GetSingleton()->GetMenu<RE::CraftingMenu>();
			const auto subMenu = menu ? menu->GetCraftingSubMenu() : nullptr;

			RE::GFxValue index;
			if (!subMenu || !a_entry.IsObject() || !a_entry.GetMember("itemIndex", std::addressof(index)) || !index.IsNumber() || index.GetNumber() < 0) {
				return false;
			}

			return CraftingRows::GetFavoriteItem(subMenu, static_cast<std::uint32_t>(index.GetNumber())) != nullptr;
		}

		bool CreateStar(RE::GFxValue& a_row, RE::GFxValue& a_clip)
		{
			if (!a_row.CreateEmptyMovieClip(std::addressof(a_clip), STAR_CLIP)) {
				return false;
			}

			a_clip.Invoke("beginFill", std::array{ RE::GFxValue{ COLOR }, RE::GFxValue{ 100.0 } });
			a_clip.Invoke("moveTo", std::array{ RE::GFxValue{ START_X }, RE::GFxValue{ START_Y } });
			for (const auto& [controlX, controlY, x, y] : OUTLINE) {
				a_clip.Invoke("curveTo", std::array{ RE::GFxValue{ controlX }, RE::GFxValue{ controlY }, RE::GFxValue{ x }, RE::GFxValue{ y } });
			}
			a_clip.Invoke("endFill");
			return true;
		}

		void UpdateStar(RE::GFxValue& a_row, const RE::GFxValue& a_nameField, const RE::GFxValue& a_entry, const RE::GFxValue& a_state)
		{
			const auto hasStar = HasStar(a_entry);

			RE::GFxValue clip;
			const auto   hasClip = a_row.GetMember(STAR_CLIP, std::addressof(clip)) && clip.IsDisplayObject();
			if (hasClip) {
				clip.SetMember("_visible", hasStar);
			}

			// The background is resized by the interface to fill the whole row
			RE::GFxValue background;
			if (!hasStar || !a_row.GetMember("background", std::addressof(background)) || !background.IsObject() || (!hasClip && !CreateStar(a_row, clip))) {
				return;
			}

			const auto rowHeight = GetNumber(background, "_height");
			const auto size = rowHeight * ICON_SIZE;

			// After the poison and stolen icons, when they are shown
			const auto icons = (IsTrue(a_entry, "isPoisoned") ? 1 : 0) +
			                   ((IsTrue(a_entry, "isStolen") || IsTrue(a_entry, "isStealing")) && IsTrue(a_state, "showStolenIcon") ? 1 : 0);

			clip.SetMember("_xscale", 100.0 * SCALE_X * size / CLIP_SIZE);
			clip.SetMember("_yscale", 100.0 * SCALE_Y * size / CLIP_SIZE);
			clip.SetMember("_x", GetNumber(a_nameField, "_x") + GetNumber(a_nameField, "_width") + NAME_MARGIN + icons * size * ICON_SPACING);
			clip.SetMember("_y", rowHeight * ICON_TOP);
		}

		// Replaces CraftingListEntry.formatName(nameField, entry, state), which the interface calls each
		// time it draws a row
		class FormatName : public RE::GFxFunctionHandler
		{
		public:
			void Call(Params& a_params) override
			{
				if (!a_params.thisPtr) {
					return;
				}
				a_params.thisPtr->Invoke(ORIGINAL_FORMAT_NAME, nullptr, a_params.args, a_params.argCount);
				if (a_params.argCount >= 3) {
					UpdateStar(*a_params.thisPtr, a_params.args[0], a_params.args[1], a_params.args[2]);
				}
			}
		};

		bool ReplaceFormatName(RE::GFxMovieView* a_movie)
		{
			RE::GFxValue prototype;
			RE::GFxValue original;
			if (!a_movie->GetVariable(std::addressof(prototype), ROW_PROTOTYPE) || !prototype.IsObject() ||
				!prototype.GetMember(FORMAT_NAME, std::addressof(original)) || !original.IsObject()) {
				return false;
			}

			RE::GFxValue replacement;
			const auto   handler = RE::make_gptr<FormatName>();
			a_movie->CreateFunction(std::addressof(replacement), handler.get());
			return prototype.SetMember(ORIGINAL_FORMAT_NAME, original) && prototype.SetMember(FORMAT_NAME, replacement);
		}
	}

	void Prepare(RE::CraftingSubMenus::CraftingSubMenu* a_menu)
	{
		const auto movie = a_menu->view.get();
		if (!movie || !a_menu->craftingMenu.IsObject()) {
			return;
		}

		RE::GFxValue ready;
		if (movie->GetVariable(std::addressof(ready), READY_FLAG) && ready.IsBool()) {
			return;
		}
		movie->SetVariable(READY_FLAG, RE::GFxValue{ true });

		const auto replaced = ReplaceFormatName(movie);
		logs::debug("Crafting menu: stars {}", replaced ? "available" : "not supported by this interface");
		if (replaced) {
			a_menu->craftingMenu.Invoke("UpdateItemList", std::array{ RE::GFxValue{ false } });
		}
	}
}
