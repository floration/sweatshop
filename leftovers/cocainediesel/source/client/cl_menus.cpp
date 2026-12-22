#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "client/assets.h"
#include "client/audio/api.h"
#include "client/client.h"
#include "client/clay.h"
#include "client/dev_tools.h"
#include "client/keys.h"
#include "client/demo_browser.h"
#include "client/server_browser.h"
#include "client/renderer/renderer.h"
#include "client/platform/api.h"
#include "qcommon/array.h"
#include "qcommon/maplist.h"
#include "qcommon/time.h"
#include "qcommon/version.h"
#include "gameshared/vsays.h"

#include "cgame/cg_local.h"

#include "clay/clay.h"

#include "sdl/SDL3/SDL_video.h"

struct UI_Color {
	ImU32 imu32;
	Clay_Color clay;

	constexpr UI_Color( MultiTypeColor diesel_color ):
		imu32( IM_COL32( diesel_color.srgb.r, diesel_color.srgb.g, diesel_color.srgb.b, diesel_color.srgb.a ) ),
		clay{ float( diesel_color.srgb.r ), float( diesel_color.srgb.g ), float( diesel_color.srgb.b ), float( diesel_color.srgb.a ) } {}
};

// static constexpr UI_Color ui_diesel_green( diesel_green );
static constexpr UI_Color ui_diesel_grey( diesel_grey );
// static constexpr UI_Color ui_diesel_red( diesel_red );
static constexpr UI_Color ui_diesel_yellow( diesel_yellow );

static constexpr UI_Color ui_white( white );
static constexpr UI_Color ui_black( black );
static constexpr UI_Color ui_dark( dark );
// static constexpr UI_Color ui_red( red );
// static constexpr UI_Color ui_green( green );
// static constexpr UI_Color ui_yellow( yellow );

enum UIState {
	UIState_Hidden,
	UIState_MainMenu,
	UIState_Connecting,
	UIState_GameMenu,
	UIState_DemoMenu,
	UIState_DevTool,
};

enum MenuState {
	MenuState_Main,
	MenuState_License,
	MenuState_Locker,
	MenuState_Replays,
	MenuState_ServerBrowser,
	MenuState_Ranked,
	MenuState_CreateServerGladiator,
	MenuState_CreateServerBomb,
	MenuState_Settings,
	MenuState_Extras,
	MenuState_Career,
	MenuState_Loadout,
	MenuState_Vote,
	MenuState_DevColorCorrection,
	MenuState_Exit,
};

enum DemoMenuState {
	DemoMenuState_Menu,
	DemoMenuState_Settings,
};

enum SettingsState {
	SettingsState_General,
	SettingsState_Controls,
	SettingsState_Video,
	SettingsState_Audio,
	SettingsState_Dev,
};

static UIState uistate;

static MenuState menu_state;
static DemoMenuState demomenu_state;

static DevToolRenderCallback devtool_render_callback;
static DevToolCleanupCallback devtool_cleanup_callback;

static Optional< size_t > selected_server;

static bool yolodemo;

static Loadout loadout;

static SettingsState settings_state;
static bool reset_video_settings;
static float sensivity_range[] = { 0.25f, 10.0f };

static size_t selected_mask = 0;
static NonRAIIDynamicArray< char * > masks;
static Span< const char > MASKS_DIR = "models/masks/";

static void ImGuiHorizontalGradient( const ImVec2 & top_left, const ImVec2 & size, const ImU32 & left_color, const ImU32 & right_color ) {
	ImDrawList* draw_list = ImGui::GetActiveOrBackgroundDrawList();
 	draw_list->AddRectFilledMultiColor( top_left, top_left + size, left_color, right_color, right_color, left_color );
}

/*static void ImGuiVerticalGradient( const ImVec2 & top_left, const ImVec2 & size, const ImU32 & top_color, const ImU32 & bottom_color ) {
	ImDrawList* draw_list = ImGui::GetActiveOrBackgroundDrawList();
 	draw_list->AddRectFilledMultiColor( top_left, top_left + size, top_color, top_color, bottom_color, bottom_color );
}*/

static void ClayVerticalSpacing( Clay_SizingAxis spacing ) {
	CLAY( { .layout = { .sizing = { .height = spacing } } } );
}

static void ClayHorizontalSpacing( Clay_SizingAxis spacing ) {
	CLAY( { .layout = { .sizing = { .width = spacing } } } );
}

struct ClayCallbackAndUserdata {
	ClayCustomElementCallback callback;
	void * userdata;
};

static ClayCustomElementConfig * ClayImGui( ClayCustomElementCallback callback, void * userdata = NULL ) {
	return Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_Callback,
		.callback = {
			.f = []( const Clay_BoundingBox & bounds, void * userdata ) {
				ImGui::SetCursorPos( Vec2( bounds.x, bounds.y ) );
				const ClayCallbackAndUserdata * cb = ( const ClayCallbackAndUserdata * ) userdata;
				cb->callback( bounds, cb->userdata );
			},
			.userdata = Clone( ClayAllocator(), ClayCallbackAndUserdata { callback, userdata } ),
		},
	} );
}

static FittedTextShadow ClayTextShadow( Vec4 color, float offset ) {
	return FittedTextShadow {
		.color = color,
		.offset = offset * GetContentScale(),
		.angle = 40.0f,
	};
}

static ClayCustomElementConfig * ClayTextCustom( Span<const char> text, const Clay_TextElementConfig & config, XAlignment alignment = XAlignment_Left, const Optional<FittedTextShadow> shadow = {} ) {
	return Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_FittedText,
		.fitted_text = {
			.text = AllocateClayString( text ),
			.config = config,
			.alignment = alignment,
			.border_color = black.linear,
			.shadow = shadow,
		},
	} );
}

using ClayButtonDrawCallback = void (*)(const Clay_BoundingBox &, bool, void *);
using ClayButtonPressedCallback = void (*)(const Clay_BoundingBox &, void * userdata);

struct ClayButtonData {
	Span<const char> id;
	ClayButtonDrawCallback draw_callback;
	ClayButtonPressedCallback press_callback;
	void * userdata;
};

template <bool INSTANT_CLICK>
static void ClayButton( const Clay_BoundingBox & bounds, void * userdata ) {
	ClayButtonData * button_data = ( ClayButtonData * ) userdata;

	ImGui::SetCursorPos( Vec2( bounds.x, bounds.y ) );

	bool pressed = false;
	if constexpr ( INSTANT_CLICK ) {
		// used for sliders for example
		ImGuiIO & io = ImGui::GetIO();
		pressed = io.MousePos.x > bounds.x && io.MousePos.x < (bounds.x + bounds.width) &&
				  io.MousePos.y > bounds.y && io.MousePos.y < (bounds.y + bounds.height) &&
				  io.MouseDown[0];
	} else {
		ImGui::PushID( button_data->id );
		pressed = ImGui::InvisibleButton( "", ImVec2( bounds.width, bounds.height ) );
		ImGui::PopID();
	}

	if( pressed ) {
		button_data->press_callback( bounds, button_data->userdata );
		if constexpr ( !INSTANT_CLICK ) {
			PlaySFX( "sounds/ui/click" );
		}
	}

	if( ImGui::IsItemHoveredThisFrame() ) {
		if constexpr ( !INSTANT_CLICK ) {
			PlaySFX( "sounds/ui/hover" );
		}
	}

	button_data->draw_callback( bounds, ImGui::IsItemHovered(), button_data->userdata );
}

template <bool INSTANT_CLICK>
static ClayCustomElementConfig * ClayButtonCustom( Span<const char> imgui_id, void * userdata, ClayButtonDrawCallback draw, ClayButtonPressedCallback press ) {
	ClayButtonData * button_data = Clone( ClayAllocator(), ClayButtonData{ imgui_id, draw, press, userdata } );

	return ClayImGui( ClayButton<INSTANT_CLICK>, button_data );
}

static void MainMenuBackground( const Clay_BoundingBox & bounds, void * userdata ) {
	//const Material * pattern = FindMaterial( "hud/diagonal_pattern" );

	//Vec2 half_pixel = HalfPixelSize( pattern );
	Draw2DBox( bounds.x, bounds.y, bounds.width, bounds.height, cls.white_material, dark.linear );
	//Draw2DBoxUV( bounds.x, bounds.y, bounds.width, bounds.height, Vec2( 0.0f, 0.0f ), Vec2( bounds.width / pattern->texture->width, bounds.height / pattern->texture->height ), pattern );
}


static void ResetServerBrowser() {
	selected_server = NONE;
}

static void ClearMasksList() {
	for( char * mask : masks ) {
		Free( sys_allocator, mask );
	}
	masks.clear();
}

static void SetMask( const char * mask_name ) {
	Cvar_Set( "cg_mask", MakeSpan( mask_name ) );
}

static void RefreshMasksList() {
	TracyZoneScoped;

	TempAllocator temp = cls.frame_arena.temp();
	ClearMasksList();

	masks.add( CopyString( sys_allocator, "None" ) );
	for( Span< const char > path : AssetPaths() ) {
		if( !StartsWith( path, MASKS_DIR ) || !EndsWith( path, ".glb" ) )
			continue;

		masks.add( ( *sys_allocator )( "{}", StripPrefix( StripExtension( path ), MASKS_DIR ) ) );
	}

	Span< const char > mask = Cvar_String( "cg_mask" );
	for( size_t i = 0; i < masks.size(); i++ ) {
		if( StrEqual( mask, temp( "{}{}", MASKS_DIR, masks[ i ] ) ) ) {
			selected_mask = i;
			return;
		}
	}

	SetMask( masks[ 0 ] );
}

static void Refresh() {
	ResetServerBrowser();
	RefreshServerBrowser();
}

void UI_Init() {
	masks.init( sys_allocator );
	RefreshMasksList();
	yolodemo = false;

	UI_ShowMainMenu();
	reset_video_settings = true;

	devtool_render_callback = NULL;
	devtool_cleanup_callback = NULL;
}

void UI_Shutdown() {
	ClearMasksList();
	masks.shutdown();

	if( devtool_cleanup_callback ) {
		devtool_cleanup_callback();
	}
}

static void SettingLabel( Span< const char > label ) {
	ImGui::AlignTextToFramePadding();
	ImGui::Text( label );
	float col = ImGui::GetWindowWidth() * 0.40f;
	if( ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x + 12 < col )
		ImGui::SameLine( col );
}

extern bool HasSetting( Span< const char > name );

/*
 * settings rows: label on the left, control on the right
 */

static ImVec2 setting_row_end;

static void BeginSettingRow( Span< const char > label ) {
	float scale = GetContentScale();
	ImVec2 pos = ImGui::GetCursorScreenPos();
	float width = ImGui::GetContentRegionAvail().x;
	float height = 42.0f * scale;

	bool hovered = ImGui::IsWindowHovered( ImGuiHoveredFlags_ChildWindows ) && ImGui::IsMouseHoveringRect( pos, pos + ImVec2( width, height ) );
	ImDrawList * draw_list = ImGui::GetWindowDrawList();
	draw_list->AddRectFilled( pos, pos + ImVec2( width, height ), hovered ? IM_COL32( 62, 62, 62, 255 ) : IM_COL32( 44, 44, 44, 255 ) );

	ImVec2 text_pos = pos + ImVec2( 14.0f * scale, 0.5f * ( height - ImGui::GetTextLineHeight() ) );
	draw_list->AddText( text_pos, ImGui::GetColorU32( ImGuiCol_Text ), label.begin(), label.end() );

	float control_x = width * 0.42f;
	ImGui::SetCursorScreenPos( pos + ImVec2( control_x, 0.5f * ( height - ImGui::GetFrameHeight() ) ) );
	ImGui::SetNextItemWidth( width - control_x - 8.0f * scale );

	setting_row_end = pos + ImVec2( 0.0f, height );
}

static void EndSettingRow() {
	ImGui::SetCursorScreenPos( setting_row_end );
	ImGui::Dummy( ImVec2( 0.0f, 0.0f ) );
}

static float SettingControlWidth() {
	return ImGui::GetContentRegionAvail().x - 8.0f * GetContentScale();
}

static void SettingsHeader( Span< const char > title ) {
	float scale = GetContentScale();
	ImGui::Dummy( ImVec2( 0.0f, 2.0f * scale ) );

	ImVec2 pos = ImGui::GetCursorScreenPos();
	ImVec2 size = ImVec2( ImGui::GetContentRegionAvail().x, 36.0f * scale );
	ImGuiHorizontalGradient( pos, size, IM_COL32( 120, 120, 120, 255 ), IM_COL32( 26, 26, 26, 255 ) );

	ScopedFont( cls.medium_italic_font );
	ImVec2 text_pos = pos + ImVec2( 12.0f * scale, 0.5f * ( size.y - ImGui::GetTextLineHeight() ) );
	ImDrawList * draw_list = ImGui::GetWindowDrawList();
	draw_list->AddText( text_pos + ImVec2( 2.0f, 2.0f ) * scale, IM_COL32( 0, 0, 0, 255 ), title.begin(), title.end() );
	draw_list->AddText( text_pos, IM_COL32( 255, 255, 255, 255 ), title.begin(), title.end() );
	ImGui::Dummy( size );
}

static void SettingsNote( Span< const char > note ) {
	ImGui::Indent( 14.0f * GetContentScale() );
	ScopedColor( ImGuiCol_Text, IM_COL32( 170, 170, 170, 255 ) );
	ImGui::PushTextWrapPos( 0.0f );
	ImGui::Text( note );
	ImGui::PopTextWrapPos();
	ImGui::Unindent( 14.0f * GetContentScale() );
}

static bool YellowButton( const char * label, ImVec2 size, bool selected ) {
	if( !selected )
		return ImGui::Button( label, size );
	ScopedColor( ImGuiCol_Button, IM_COL32( 255, 204, 38, 255 ) );
	ScopedColor( ImGuiCol_ButtonHovered, IM_COL32( 255, 217, 92, 255 ) );
	ScopedColor( ImGuiCol_ButtonActive, IM_COL32( 255, 217, 92, 255 ) );
	ScopedColor( ImGuiCol_Text, IM_COL32( 0, 0, 0, 255 ) );
	return ImGui::Button( label, size );
}

static bool SettingToggle( const char * id, bool * on ) {
	ImGui::PushID( id );
	bool pressed = YellowButton( *on ? "ON" : "OFF", ImVec2( 90.0f * GetContentScale(), 0.0f ), *on );
	ImGui::PopID();
	if( pressed ) {
		*on = !*on;
	}
	return pressed;
}

// draws the filled part of a slider, call it right before the slider
static void SliderFill( float t ) {
	ImVec2 pos = ImGui::GetCursorScreenPos();
	ImVec2 size = ImVec2( ImGui::CalcItemWidth(), ImGui::GetFrameHeight() );
	ImDrawList * draw_list = ImGui::GetWindowDrawList();
	draw_list->AddRectFilled( pos, pos + size, IM_COL32( 14, 14, 14, 255 ) );
	draw_list->AddRectFilled( pos, pos + ImVec2( size.x * Clamp01( t ), size.y ), IM_COL32( 122, 97, 18, 255 ) );
}

static bool RowSliderInt( Span< const char > label, int * x, int lo, int hi, const char * format = "%d" ) {
	BeginSettingRow( label );
	ImGui::PushID( label );
	SliderFill( float( *x - lo ) / float( hi - lo ) );
	ScopedColor( ImGuiCol_FrameBg, IM_COL32( 0, 0, 0, 0 ) );
	bool changed = ImGui::SliderInt( "##value", x, lo, hi, format, ImGuiSliderFlags_AlwaysClamp );
	ImGui::PopID();
	EndSettingRow();
	return changed;
}

static bool RowSliderFloat( Span< const char > label, float * x, float lo, float hi, const char * format = "%.2f" ) {
	BeginSettingRow( label );
	ImGui::PushID( label );
	SliderFill( ( *x - lo ) / ( hi - lo ) );
	ScopedColor( ImGuiCol_FrameBg, IM_COL32( 0, 0, 0, 0 ) );
	bool changed = ImGui::SliderFloat( "##value", x, lo, hi, format, ImGuiSliderFlags_AlwaysClamp );
	ImGui::PopID();
	EndSettingRow();
	return changed;
}

static void CvarTextbox( Span< const char > label, Span< const char > cvar_name, size_t max_len ) {
	if( !HasSetting( cvar_name ) ) return;

	TempAllocator temp = cls.frame_arena.temp();
	char * buf = AllocMany< char >( &temp, max_len + 1 );
	ggformat( buf, max_len + 1, "{}", Cvar_String( cvar_name ) );

	BeginSettingRow( label );
	ImGui::PushID( cvar_name );
	bool changed = ImGui::InputText( "##value", buf, max_len + 1 );
	ImGui::PopID();
	EndSettingRow();

	if( changed ) Cvar_Set( cvar_name, MakeSpan( buf ) );
}

static void CvarCheckbox( Span< const char > label, Span< const char > cvar_name ) {
	if( !HasSetting( cvar_name ) ) return;

	bool val = Cvar_Bool( cvar_name );
	BeginSettingRow( label );
	ImGui::PushID( cvar_name );
	bool changed = SettingToggle( "value", &val );
	ImGui::PopID();
	EndSettingRow();

	if( changed ) Cvar_Set( cvar_name, val ? "1" : "0" );
}

static void CvarSliderInt( Span< const char > label, Span< const char > cvar_name, int lo, int hi ) {
	if( !HasSetting( cvar_name ) ) return;
	TempAllocator temp = cls.frame_arena.temp();

	int val = Cvar_Integer( cvar_name );
	if( RowSliderInt( label, &val, lo, hi ) ) {
		Cvar_Set( cvar_name, temp.sv( "{}", val ) );
	}
}

static void CvarSliderFloat( Span< const char > label, Span< const char > cvar_name, float lo, float hi ) {
	if( !HasSetting( cvar_name ) ) return;
	TempAllocator temp = cls.frame_arena.temp();

	float val = Cvar_Float( cvar_name );
	if( RowSliderFloat( label, &val, lo, hi ) ) {
		Cvar_Set( cvar_name, RemoveTrailingZeroesFloat( temp.sv( "{}", val ) ) );
	}
}

Optional< Key > KeyFromImGui( ImGuiKey imgui );

static void KeyBindButton( Span< const char > label, Span< const char > command ) {
	static Key rebinding_key = Key_Count;
	auto CloseRebindingPopup = []() {
		rebinding_key = Key_Count;
		ImGui::CloseCurrentPopup();
	};

	TempAllocator temp = cls.frame_arena.temp();

	BeginSettingRow( label );
	ImGui::PushID( label );

	Optional< Key > key1, key2;
	GetKeyBindsForCommand( command, &key1, &key2 );

	bool rebinding = false;
	float gap = 4.0f * GetContentScale();
	float x_width = ImGui::GetFrameHeight();
	float bind_width = Max2( 48.0f, ( SettingControlWidth() - 2.0f * x_width - 3.0f * gap ) * 0.5f );

	auto BindSlot = [&]( const char * id, Optional< Key > key, bool enabled ) {
		ImGui::PushID( id );
		ImGui::BeginDisabled( !enabled );
		if( ImGui::Button( key.exists ? temp( "{}", KeyName( key.value ) ) : "-", ImVec2( bind_width, 0 ) ) ) {
			rebinding = true;
			rebinding_key = key.exists ? key.value : Key_Count;
		}
		ImGui::EndDisabled();
		ImGui::SameLine( 0.0f, gap );
		if( key.exists ) {
			ScopedColor( ImGuiCol_ButtonHovered, IM_COL32( 200, 30, 50, 255 ) );
			ScopedStyle( ImGuiStyleVar_FramePadding, ImVec2( 0.0f, ImGui::GetStyle().FramePadding.y ) );
			if( ImGui::Button( "X", ImVec2( x_width, 0 ) ) ) {
				UnbindKey( key.value );
			}
		}
		else {
			ImGui::Dummy( ImVec2( x_width, ImGui::GetFrameHeight() ) );
		}
		ImGui::PopID();
	};

	BindSlot( "key1", key1, true );
	ImGui::SameLine( 0.0f, gap );
	BindSlot( "key2", key2, key1.exists );

	if( rebinding ) {
		ImGui::OpenPopup( "modal" );
	}

	if( ImGui::BeginPopupModal( "modal", NULL, ImGuiWindowFlags_NoDecoration ) ) {
		ImGui::Text( "Press a key to set a new bind, or Escape to cancel" );

		ImGuiIO & io = ImGui::GetIO();
		if( ImGui::Shortcut( ImGuiKey_Escape ) ) {
			CloseRebindingPopup();
		}
		else {
			for( ImGuiKey i = ImGuiKey_NamedKey_BEGIN; i < ImGuiKey_NamedKey_END; i++ ) {
				if( ImGui::IsKeyPressed( i ) ) {
					Optional< Key > key = KeyFromImGui( i );
					if( key.exists ) {
						if( rebinding_key != Key_Count ) {
							UnbindKey( rebinding_key );
						}

						SetKeyBind( key.value, command );
						CloseRebindingPopup();
					}
				}
			}

			if( io.MouseWheel != 0.0f ) {
				SetKeyBind( io.MouseWheel > 0.0f ? Key_MouseWheelUp : Key_MouseWheelDown, command );
				CloseRebindingPopup();
			}
		}

		ImGui::EndPopup();
	}

	ImGui::PopID();
	EndSettingRow();
}

static Span< const char > SelectableMapList( bool include_gladiator ) {
	TempAllocator temp = cls.frame_arena.temp();
	Span< Span< const char > > maps = GetMapList();
	static size_t selected_map = 0;

	// Don't select the gladiator map if it was selected
	if ( StrEqual( maps[ selected_map ], "gladiator" ) ) {
		selected_map = (selected_map + 1) % maps.n;
	}

	ImGui::PushItemWidth( 200 * GetContentScale() );
	if( ImGui::BeginCombo( "##map", temp( "{}", maps[ selected_map ] ) ) ) {
		for( size_t i = 0; i < maps.n; i++ ) {
			if( !include_gladiator && StrEqual( maps[ i ], "gladiator" ) )
				continue;

			if( ImGui::Selectable( temp( "{}", maps[ i ] ), i == selected_map ) )
				selected_map = i;
			if( i == selected_map )
				ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
	ImGui::PopItemWidth();

	return ( selected_map < maps.n ? maps[ selected_map ] : "" );
}

static Span< const char > SelectablePlayerList() {
	TempAllocator temp = cls.frame_arena.temp();
	DynamicArray< const char * > players( &temp );

	for( int i = 0; i < client_gs.maxclients; i++ ) {
		Span< const char > name = PlayerName( i );
		if( name != "" && !ISVIEWERENTITY( i + 1 ) ) {
			players.add( temp( "{}", name ) );
		}
	}

	if( players.size() == 0 ) {
		return "";
	}

	static size_t selected_player = 0;

	ImGui::PushItemWidth( 200 * GetContentScale() );
	if( ImGui::BeginCombo( "##players", players[ selected_player ] ) ) {
		for( size_t i = 0; i < players.size(); i++ ) {
			if( ImGui::Selectable( players[ i ], i == selected_player ) )
				selected_player = i;
			if( i == selected_player )
				ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
	ImGui::PopItemWidth();

	return selected_player < players.size() ? MakeSpan( players[ selected_player ] ) : "";
}

static void Locker() {
	SettingLabel( "Mask" );

	ImGui::PushItemWidth( 200 * GetContentScale() );
	if( ImGui::BeginCombo( "##masks", masks[ selected_mask ] ) ) {
		for( size_t i = 0; i < masks.size(); i++ ) {
			if( ImGui::Selectable( masks[ i ], i == selected_mask ) ) {
				selected_mask = i;
				SetMask( masks[ i ] );
			}

			if( i == selected_mask ) {
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}
	ImGui::PopItemWidth();
}

static void SettingsGeneral() {
	SettingsHeader( "PLAYER" );
	CvarTextbox( "Name", "name", MAX_NAME_CHARS );

	SettingsHeader( "CROSSHAIR" );
	CvarSliderInt( "Size", "cg_crosshair_size", 1, 50 );
	CvarSliderInt( "Gap", "cg_crosshair_gap", 0, 50 );
	CvarCheckbox( "Dynamic", "cg_crosshair_dynamic" );

	SettingsHeader( "HUD" );
	CvarCheckbox( "Show chat", "cg_chat" );
	CvarCheckbox( "Show key hints", "cg_showHotkeys" );
	CvarCheckbox( "Show FPS", "cg_showFPS" );
	CvarCheckbox( "Show speed", "cg_showSpeed" );

	CvarCheckbox( "Colorblind team colors", "cg_colorBlind" );
	{
		TempAllocator temp = cls.frame_arena.temp();
		BeginSettingRow( "Team colors" );
		ImGui::AlignTextToFramePadding();
		for( Team i = Team_One; i < Team_Count; i++ ) {
			if( i != Team_One ) {
				ImGui::SameLine( 0.0f, 14.0f * GetContentScale() );
			}
			ImGui::Text( "%s", temp( "{}{}", ImGuiColorToken( CG_RealTeamColor( i ) ), i ) );
		}
		EndSettingRow();
	}
}

static void SettingsControls() {
	enum KeysPage { KeysPage_Game, KeysPage_Weapons, KeysPage_Mouse, KeysPage_Voices, KeysPage_Misc, KeysPage_Count };
	static constexpr const char * page_names[] = { "Game", "Weapons", "Mouse", "Voices", "Misc" };
	static KeysPage page = KeysPage_Game;
	static bool confirm_reset = false;

	TempAllocator temp = cls.frame_arena.temp();

	float gap = 4.0f * GetContentScale();
	float tab_width = ( ImGui::GetContentRegionAvail().x - gap * ( KeysPage_Count - 1 ) ) / KeysPage_Count;
	for( int i = 0; i < KeysPage_Count; i++ ) {
		if( i > 0 ) {
			ImGui::SameLine( 0.0f, gap );
		}
		if( YellowButton( page_names[ i ], ImVec2( tab_width, 0.0f ), page == i ) ) {
			page = KeysPage( i );
			confirm_reset = false;
		}
	}

	// the tabs stay put while the binds scroll
	ImGui::PushID( page );
	ImGui::BeginChild( "binds" );

	switch( page ) {
		case KeysPage_Game:
			SettingsHeader( "MOVEMENT" );
			KeyBindButton( "Forward", "+forward" );
			KeyBindButton( "Back", "+back" );
			KeyBindButton( "Left", "+left" );
			KeyBindButton( "Right", "+right" );
			KeyBindButton( "Movement ability 1", "+ability1" );
			KeyBindButton( "Movement ability 2", "+ability2" );

			SettingsHeader( "COMBAT" );
			KeyBindButton( "Attack", "+attack1" );
			KeyBindButton( "Scope / alt fire", "+attack2" );
			KeyBindButton( "Reload", "+reload" );
			KeyBindButton( "Use gadget", "+gadget" );
			KeyBindButton( "Plant bomb", "+plant" );
			KeyBindButton( "Drop bomb", "drop" );
			KeyBindButton( "Pick loadout", "loadoutmenu" );
			KeyBindButton( "Scoreboard", "+scores" );

			SettingsHeader( "CHAT" );
			KeyBindButton( "Chat", "chat" );
			KeyBindButton( "Team chat", "teamchat" );
			KeyBindButton( "Spray", "spray" );
			break;

		case KeysPage_Weapons:
			SettingsHeader( "WEAPONS" );
			KeyBindButton( "Melee", "weapon 1" );
			KeyBindButton( "Primary", "weapon 2" );
			KeyBindButton( "Secondary", "weapon 3" );
			KeyBindButton( "Backup", "weapon 4" );
			KeyBindButton( "Special", "weapon 5" );
			KeyBindButton( "Next weapon", "weapnext" );
			KeyBindButton( "Previous weapon", "weapprev" );
			KeyBindButton( "Last weapon", "lastweapon" );
			break;

		case KeysPage_Mouse:
			SettingsHeader( "MOUSE" );
			CvarSliderFloat( "Sensitivity", "sensitivity", sensivity_range[ 0 ], sensivity_range[ 1 ] );
			CvarSliderFloat( "Horizontal scale", "horizontalsensscale", 0.5f, 2.0f );
			CvarCheckbox( "Invert Y axis", "m_invertY" );
			SettingsNote( "Sensitivity is the same as CSGO/TF2/etc" );
			break;

		case KeysPage_Voices:
			SettingsHeader( "VOICE LINES" );
			for( Vsay vsay : vsays ) {
				KeyBindButton( vsay.description, temp.sv( "vsay {}", vsay.short_name ) );
			}
			break;

		case KeysPage_Misc:
			SettingsHeader( "MATCH" );
			KeyBindButton( "Vote yes", "vote_yes" );
			KeyBindButton( "Vote no", "vote_no" );
			KeyBindButton( "Join/Switch team", "join" );
			KeyBindButton( "Ready up", "toggleready" );
			KeyBindButton( "Sit out", "spectate" );
			KeyBindButton( "Screenshot", "screenshot" );

			SettingsHeader( "RESET" );
			BeginSettingRow( "All keys back to default" );
			if( !confirm_reset ) {
				if( ImGui::Button( "Reset keys", ImVec2( SettingControlWidth(), 0.0f ) ) ) {
					confirm_reset = true;
				}
			}
			else {
				ScopedColor( ImGuiCol_Button, IM_COL32( 200, 30, 50, 255 ) );
				if( ImGui::Button( "Click again to wipe your binds", ImVec2( SettingControlWidth(), 0.0f ) ) ) {
					UnbindAllKeys();
					ExecDefaultCfg();
					confirm_reset = false;
				}
			}
			EndSettingRow();
			break;

		default: break;
	}

	ImGui::EndChild();
	ImGui::PopID();
}

static const char * ShadowQualityToString( ShadowQuality mode ) {
	switch( mode ) {
		case ShadowQuality_Low: return "Low";
		case ShadowQuality_Medium: return "Medium";
		case ShadowQuality_High: return "High";
		case ShadowQuality_Ultra: return "Ultra";
		default: return "";
	};
}

static void SettingsVideo() {
	static WindowMode mode;

	TempAllocator temp = cls.frame_arena.temp();

	if( reset_video_settings ) {
		mode = GetWindowMode();
		reset_video_settings = false;
	}

	SettingsHeader( "DISPLAY" );

	BeginSettingRow( "Fullscreen" );
	SettingToggle( "fullscreen", &mode.fullscreen );
	EndSettingRow();

	if( mode.fullscreen ) {
		int num_monitors = 0;
		SDL_DisplayID * monitors = SDL_GetDisplays( &num_monitors );
		defer { SDL_free( monitors ); };

		if( num_monitors > 1 ) {
			if( mode.monitor < 0 || mode.monitor >= num_monitors ) mode.monitor = 0;

			BeginSettingRow( "Monitor" );
			if( ImGui::BeginCombo( "##monitor", SDL_GetDisplayName( monitors[ mode.monitor ] ) ) ) {
				for( int i = 0; i < num_monitors; i++ ) {
					ImGui::PushID( i );
					if( ImGui::Selectable( SDL_GetDisplayName( monitors[ i ] ), mode.monitor == i ) ) {
						mode.monitor = i;
					}
					ImGui::PopID();
				}
				ImGui::EndCombo();
			}
			EndSettingRow();
		}
	}

	if( mode.fullscreen != GetWindowMode().fullscreen || ( mode.fullscreen && mode != GetWindowMode() ) ) {
		BeginSettingRow( "Display mode changed" );
		float gap = 4.0f * GetContentScale();
		ImVec2 size = ImVec2( ( SettingControlWidth() - gap ) * 0.5f, 0.0f );
		if( YellowButton( "Apply", size, true ) ) {
			if( !mode.fullscreen ) {
				const SDL_DisplayMode * primary_mode = SDL_GetDesktopDisplayMode( SDL_GetPrimaryDisplay() );
				mode.x = -1;
				mode.y = -1;
				mode.width = primary_mode->w * 0.8f;
				mode.height = primary_mode->h * 0.8f;
			}

			Cvar_Set( "vid_mode", temp.sv( "{}", mode ) );
			reset_video_settings = true;
		}
		ImGui::SameLine( 0.0f, gap );
		if( ImGui::Button( "Discard", size ) ) {
			reset_video_settings = true;
		}
		EndSettingRow();
	}

	{
		constexpr int values[] = { 60, 75, 120, 144, 165, 180, 200, 240, 333, 500, 1000 };

		int maxfps = Cvar_Integer( "cl_maxfps" );

		BeginSettingRow( "Max FPS" );
		if( ImGui::BeginCombo( "##cl_maxfps", temp( "{}", maxfps ) ) ) {
			for( int value : values ) {
				if( ImGui::Selectable( temp( "{}", value ), maxfps == value ) )
					Cvar_Set( "cl_maxfps", temp.sv( "{}", value ) );
				if( value == maxfps )
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();
	}

	CvarCheckbox( "Vsync", "vid_vsync" );

	SettingsHeader( "QUALITY" );

	{
		u32 samples = Cvar_Integer( "r_samples" );

		BeginSettingRow( "Anti-aliasing" );
		if( ImGui::BeginCombo( "##r_samples", samples == 1 ? "Off" : temp( "{}x", samples ) ) ) {
			for( u32 i = 1; i <= MaxMSAA; i *= 2 ) {
				if( i > 1 && !HasAnyBit( RenderBackendSupportedMSAA(), i ) )
					continue;
				if( ImGui::Selectable( i == 1 ? "Off" : temp( "{}x", i ), i == samples ) )
					Cvar_Set( "r_samples", temp.sv( "{}", i ) );
				if( i == samples )
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();
	}

	{
		int quality = Cvar_Integer( "r_shadow_quality" );

		BeginSettingRow( "Shadows" );
		if( ImGui::BeginCombo( "##r_shadow_quality", ShadowQualityToString( ShadowQuality( quality ) ) ) ) {
			for( int i = ShadowQuality_Low; i <= ShadowQuality_Ultra; i++ ) {
				if( ImGui::Selectable( ShadowQualityToString( ShadowQuality( i ) ), quality == i ) )
					Cvar_Set( "r_shadow_quality", temp.sv( "{}", i ) );
				if( i == quality )
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();
	}

	{
		static constexpr const char * filters[] = { "Off", "Noir", "Comic book", "Toxic", "Vapor", "Old film" };
		static_assert( ARRAY_COUNT( filters ) == ScreenFilter_Count );

		int filter = Clamp( 0, Cvar_Integer( "r_filter" ), ScreenFilter_Count - 1 );

		BeginSettingRow( "Screen filter" );
		if( ImGui::BeginCombo( "##r_filter", filters[ filter ] ) ) {
			for( int i = 0; i < ScreenFilter_Count; i++ ) {
				if( ImGui::Selectable( filters[ i ], filter == i ) )
					Cvar_Set( "r_filter", temp.sv( "{}", i ) );
				if( i == filter )
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();
	}

	SettingsNote( "Low FPS? Try turning anti-aliasing off and shadows down first." );
}

static void SettingsAudio() {
	SettingsHeader( "VOLUME" );
	CvarSliderFloat( "Master", "s_volume", 0.0f, 1.0f );
	CvarSliderFloat( "Music", "s_musicvolume", 0.0f, 1.0f );
	CvarCheckbox( "Mute when alt-tabbed", "s_muteinbackground" );

	SettingsHeader( "OUTPUT" );

	BeginSettingRow( "Device" );
	const char * current = StrEqual( s_device->value, "" ) ? "Default" : s_device->value;
	if( ImGui::BeginCombo( "##audio_device", current ) ) {
		if( ImGui::Selectable( "Default", StrEqual( s_device->value, "" ) ) ) {
			Cvar_Set( "s_device", "" );
		}

		TempAllocator temp = cls.frame_arena.temp();

		for( Span< const char > device : GetAudioDeviceNames( &temp ) ) {
			if( ImGui::Selectable( temp( "{}", device ), StrEqual( device, s_device->value ) ) ) {
				Cvar_Set( "s_device", device );
			}
		}
		ImGui::EndCombo();
	}
	EndSettingRow();

	BeginSettingRow( "Test sound" );
	if( ImGui::Button( "Play", ImVec2( 90.0f * GetContentScale(), 0.0f ) ) ) {
		PlaySFX( "sounds/announcer/bomb/ace" );
	}
	EndSettingRow();
}

struct SettingsCategory {
	StringHash icon_path;
	Span< const char > name;
	SettingsState state;
};

static void SettingsCategoryDraw( const Clay_BoundingBox& bounds, bool hovered, void * userdata ) {
	SettingsCategory * category = ( SettingsCategory * ) userdata;

	float padding = bounds.height * 0.15f;
	bool selected = category->state == settings_state;

	Vec4 color_not_selected = diesel_grey.linear;
	if( hovered ) {
		color_not_selected.x += 0.1f;
		color_not_selected.y += 0.1f;
		color_not_selected.z += 0.1f;
	}

	Draw2DBox(
		bounds.x, bounds.y,
		bounds.width, bounds.height,
		cls.white_material, selected ? diesel_yellow.linear : color_not_selected );

	if( !selected ) {
		float offset = GetContentScale() * 8.0f;
		Draw2DBox(
			bounds.x + padding + offset, bounds.y + padding + offset,
			bounds.height - padding * 2.0f, bounds.height - padding * 2.0f,
			FindMaterial( category->icon_path ), dark.linear );
	}

	Draw2DBox(
		bounds.x + padding, bounds.y + padding,
		bounds.height - padding * 2.0f, bounds.height - padding * 2.0f,
		FindMaterial( category->icon_path ), selected ? dark.linear : white.linear );

	float c = selected ? 0.0f : 255.0f;
	DrawClayText( category->name, {
		.textColor = { c, c, c, 255.0f },
		.fontId = ClayFont_BoldItalic,
	}, {
		.x = bounds.x + bounds.height + padding,
		.y = bounds.y + padding * 2.0f,
		.width = bounds.width - bounds.height - padding * 2.0f,
		.height = bounds.height - padding * 4.0f
	}, ClayTextShadow( black.linear, selected ? 0.0f : 8.0f ) );
}

extern WeaponDef & DevWeapon( WeaponType );
extern PerkDef & DevClass( PerkType );
extern void ResetDevRules();

static void SettingsDev() {
	if( !SV_Running() ) {
		SettingsHeader( "LOCAL GAME TWEAKS" );
		SettingsNote( "Start a local game to edit weapons, classes and match rules here." );
		return;
	}

	TempAllocator temp = cls.frame_arena.temp();

	SettingsHeader( "MATCH" );
	CvarSliderFloat( "Game speed", "timescale", 0.1f, 2.0f );
	CvarSliderInt( "Powermatch HP per player", "g_power_hp", 100, 2000 );
	SettingsNote( "Powermatch HP applies from the next round." );

	SettingsHeader( "CAMERA" );
	CvarCheckbox( "Third person", "cg_thirdPerson" );
	CvarSliderFloat( "Camera distance", "cg_thirdPersonRange", 30.0f, 320.0f );
	CvarSliderFloat( "Player model scale", "cg_dev_model_scale", 0.5f, 2.0f );

	SettingsHeader( "WEAPON" );
	{
		static WeaponType selected = Weapon_Needle;
		BeginSettingRow( "Weapon" );
		if( ImGui::BeginCombo( "##weapon", temp( "{}", DevWeapon( selected ).properties.name ) ) ) {
			for( int i = Weapon_None + 1; i < Weapon_Count; i++ ) {
				ImGui::PushID( i );
				if( ImGui::Selectable( temp( "{}", DevWeapon( WeaponType( i ) ).properties.name ), i == selected ) )
					selected = WeaponType( i );
				ImGui::PopID();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();

		WeaponDef & weapon = DevWeapon( selected );
		ImGui::PushID( "weapon" );
		RowSliderInt( "Damage", &weapon.fire.damage, 0, 200 );
		RowSliderInt( "Knockback", &weapon.fire.knockback, 0, 500 );
		RowSliderFloat( "Spread", &weapon.fire.spread, 0.0f, 0.5f, "%.3f" );
		int refire = weapon.fire.refire_time;
		if( RowSliderInt( "Time between shots", &refire, 30, 2000, "%d ms" ) )
			weapon.fire.refire_time = u16( refire );
		ImGui::PopID();
	}

	SettingsHeader( "CLASS" );
	{
		static PerkType selected = Perk_Courier;
		BeginSettingRow( "Class" );
		if( ImGui::BeginCombo( "##class", temp( "{}", DevClass( selected ).name ) ) ) {
			for( int i = Perk_None + 1; i < Perk_Count; i++ ) {
				ImGui::PushID( i );
				if( ImGui::Selectable( temp( "{}", DevClass( PerkType( i ) ).name ), i == selected ) )
					selected = PerkType( i );
				ImGui::PopID();
			}
			ImGui::EndCombo();
		}
		EndSettingRow();

		PerkDef & perk = DevClass( selected );
		ImGui::PushID( "class" );
		RowSliderFloat( "Spawn health", &perk.health, 10.0f, 300.0f, "%.0f" );
		RowSliderFloat( "Run speed", &perk.max_speed, 100.0f, 1000.0f, "%.0f" );
		RowSliderFloat( "Strafe speed", &perk.side_speed, 100.0f, 1000.0f, "%.0f" );
		RowSliderFloat( "Air acceleration", &perk.air_accel, 0.0f, 4.0f );
		ImGui::PopID();
	}

	SettingsHeader( "RESET" );
	BeginSettingRow( "Weapon and class edits" );
	if( ImGui::Button( "Undo all edits", ImVec2( SettingControlWidth(), 0.0f ) ) ) {
		ResetDevRules();
	}
	EndSettingRow();
	SettingsNote( "Edits are local, other players' games don't see them." );
}

static void SettingsContent( const Clay_BoundingBox & bounds, void * userdata ) {
	float scale = GetContentScale();
	ScopedStyle( ImGuiStyleVar_WindowPadding, ImVec2( 8.0f, 8.0f ) * scale );
	ScopedStyle( ImGuiStyleVar_FramePadding, ImVec2( 12.0f, 6.0f ) * scale );
	ScopedStyle( ImGuiStyleVar_ItemSpacing, ImVec2( 8.0f, 4.0f ) * scale );
	ScopedStyle( ImGuiStyleVar_ScrollbarSize, 10.0f * scale );
	ScopedStyle( ImGuiStyleVar_GrabMinSize, 8.0f * scale );
	ScopedColor( ImGuiCol_Button, IM_COL32( 14, 14, 14, 255 ) );
	ScopedColor( ImGuiCol_ButtonHovered, IM_COL32( 90, 90, 90, 255 ) );
	ScopedColor( ImGuiCol_FrameBg, IM_COL32( 14, 14, 14, 255 ) );
	ScopedColor( ImGuiCol_FrameBgHovered, IM_COL32( 255, 255, 255, 20 ) );
	ScopedColor( ImGuiCol_FrameBgActive, IM_COL32( 255, 255, 255, 20 ) );
	ScopedColor( ImGuiCol_SliderGrab, IM_COL32( 255, 204, 38, 255 ) );
	ScopedColor( ImGuiCol_SliderGrabActive, IM_COL32( 255, 217, 92, 255 ) );
	ScopedColor( ImGuiCol_PopupBg, IM_COL32( 14, 14, 14, 255 ) );
	ScopedColor( ImGuiCol_ModalWindowDimBg, IM_COL32( 0, 0, 0, 170 ) );

	ImGui::PushID( settings_state );
	ImGui::BeginChild( "settings content", Vec2( bounds.width, bounds.height ) );

	switch( settings_state ) {
		case SettingsState_General: SettingsGeneral(); break;
		case SettingsState_Controls: SettingsControls(); break;
		case SettingsState_Video: SettingsVideo(); break;
		case SettingsState_Audio: SettingsAudio(); break;
		case SettingsState_Dev: SettingsDev(); break;
	}

	ImGui::EndChild();
	ImGui::PopID();
}

static void Settings() {
	static constexpr SettingsCategory settings_categories[] = {
		{ "hud/settings_general", "GENERAL", SettingsState_General },
		{ "hud/settings_controls", "KEYS", SettingsState_Controls },
		{ "hud/settings_video", "VIDEO", SettingsState_Video },
		{ "hud/settings_audio", "AUDIO", SettingsState_Audio },
		{ "hud/settings", "DEV", SettingsState_Dev },
	};

	u16 padding = u16( GetContentScale() * 20.0f );

	CLAY( {
		.id = CLAY_ID_LOCAL( "Settings Menu" ),
		.layout = {
			.sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
			.padding = CLAY_PADDING_ALL( padding ),
			.childGap = padding,
			.layoutDirection = CLAY_LEFT_TO_RIGHT,
		}
	} ) {
		CLAY( {
			.id = CLAY_ID_LOCAL( "Settings Side bar" ),
			.layout = {
				.sizing = { CLAY_SIZING_PERCENT( 0.25f ), CLAY_SIZING_GROW() },
				.childGap = u16( padding / 2 ),
				.layoutDirection = CLAY_TOP_TO_BOTTOM,
			}
		} ) {
			for( size_t i = 0; i < ARRAY_COUNT( settings_categories ); i++ ) {
				SettingsCategory * category = Clone( ClayAllocator(), settings_categories[ i ] );

				CLAY( {
					.layout = { .sizing = { CLAY_SIZING_PERCENT( 1.0f ), CLAY_SIZING_GROW() } },
					.custom = { ClayButtonCustom<false>( category->name, category, SettingsCategoryDraw,
						[]( const Clay_BoundingBox & bounds, void * userdata ) {
							SettingsCategory * category = ( SettingsCategory * ) userdata;
							settings_state = category->state;
						} ) },
				} );
			}
		}

		CLAY( {
			.id = CLAY_ID_LOCAL( "Settings Sub menus" ),
			.layout = { .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() } },
			.custom = { ClayImGui( SettingsContent ) },
		} );
	}
}

// static bool LicenseCategory( TempAllocator& temp, char c, const ImU32& color, const Vec2& size, const Vec2& pos ) {
// 	constexpr auto draw_text = [] (ImDrawList * draw_list, ImFont * font, float font_size, const char * text, const Vec2& pos, const Vec2& size) {
// 		ImGui::PushFont( font );
//
// 		const Vec2 text_size = ImGui::CalcTextSize( text );
// 		ImGui::SetCursorPos( Vec2( pos.x + (size.x - text_size.x) * 0.5f, pos.y + (size.y - text_size.y) * 0.5f ) );
// 		const Vec2 global_pos = ImGui::GetCursorScreenPos();
// 		draw_list->AddText( font, font_size, global_pos, IM_COL32( 255, 255, 255, 255 ), text );
//
// 		ImGui::PopFont();
// 	};
//
// 	ImGui::SetCursorPos( pos );
//
// 	Vec2 size2 = Vec2( size.x, size.y / 3.0f );
// 	Vec2 size1 = Vec2( size.x, size.y - size2.y );
//
// 	Vec2 global_pos = ImGui::GetCursorScreenPos();
// 	ImDrawList* draw_list = ImGui::GetForegroundDrawList();
// 	draw_list->AddRectFilledMultiColor( global_pos, global_pos + size1, color, color, IM_COL32( 0, 0, 0, 255 ), IM_COL32( 0, 0, 0, 255 ) );
// 	draw_list->AddRectFilled( global_pos + Vec2( 0.0f, size1.y ), global_pos + size, color );
//
// 	const char * text1 = temp( "{}", c );
// 	draw_text( draw_list, cls.license_italic_font, 128.0f, text1, pos, size1 );
// 	draw_text( draw_list, cls.large_font, 64.0f, temp( "{} LICENSE", c ), pos + Vec2( 0.0f, size1.y ), size2 );
//
// 	ImGui::SetCursorPos( pos );
// 	ImGui::PushID( text1 );
// 	bool pressed = ImGui::InvisibleButton( "", size );
// 	ImGui::PopID();
//
// 	return pressed;
// }
//
// static void License( const Vec2& size ) {
// 	TempAllocator temp = cls.frame_arena.temp();
//
// 	const float CATEGORY_X = 32.0f;
// 	const float CATEGORY_Y = 32.0f;
// 	const Vec2 LICENSE_CATEGORY_SIZE = Vec2( (size.x - CATEGORY_X) * 0.3f, (size.y - CATEGORY_Y * 4.0f) / 3.0f );
//
// 	LicenseCategory( temp, 'B', IM_COL32( 125, 140, 255, 255 ), LICENSE_CATEGORY_SIZE, Vec2( CATEGORY_X, CATEGORY_Y ) );
// 	LicenseCategory( temp, 'A', IM_COL32( 255, 140, 16, 255 ), LICENSE_CATEGORY_SIZE, Vec2( CATEGORY_X, CATEGORY_Y + (LICENSE_CATEGORY_SIZE.y + CATEGORY_Y) ) );
// 	LicenseCategory( temp, 'S', IM_COL32( 255, 48, 48, 255 ), LICENSE_CATEGORY_SIZE, Vec2( CATEGORY_X, CATEGORY_Y + (LICENSE_CATEGORY_SIZE.y + CATEGORY_Y) * 2.0f ) );
// }

static void ServerBrowser() {
	TempAllocator temp = cls.frame_arena.temp();

	if( ImGui::Button( "discord.gg/5ZbV4mF" ) ) {
		OpenInWebBrowser( "https://discord.gg/5ZbV4mF" );
	}
	ImGui::SameLine();
	ImGui::TextWrapped( "This game is very pre-alpha so there are probably 0 players online. Join the Discord to find games!" );

	if( ImGui::Button( "Refresh" ) ) {
		Refresh();
	}

	ImGui::SameLine();
	if( ImGui::Button( "Host Bomb match" ) ) {
		menu_state = MenuState_CreateServerBomb;
	}

	ImGui::SameLine();
	if( ImGui::Button( "Host Gladiator match" ) ) {
		menu_state = MenuState_CreateServerGladiator;
	}

	ImGui::BeginChild( "servers" );
	ImGui::Columns( 4, "serverbrowser", false );

	ImGui::Text( "Server" );
	ImGui::NextColumn();
	ImGui::Text( "Map" );
	ImGui::NextColumn();
	ImGui::Text( "Players" );
	ImGui::NextColumn();
	ImGui::Text( "Ping" );
	ImGui::NextColumn();

	Span< const ServerBrowserEntry > servers = GetServerBrowserEntries();
	for( size_t i = 0; i < servers.n; i++ ) {
		if( ImGui::Selectable( servers[ i ].name, i == selected_server, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick ) ) {
			if( ImGui::IsMouseDoubleClicked( 0 ) ) {
				CL_Connect( servers[ i ].address );
			}
			selected_server = i;
		}
		ImGui::NextColumn();

		ImGui::Text( "%s", servers[ i ].map );
		ImGui::NextColumn();
		ImGui::Text( "%d/%d", servers[ i ].num_players, servers[ i ].max_players );
		ImGui::NextColumn();
		ImGui::Text( "%d", servers[ i ].ping );
		ImGui::NextColumn();
	}

	ImGui::Columns( 1 );
	ImGui::EndChild();
}

static void DemoBrowser() {
	TempAllocator temp = cls.frame_arena.temp();

	if( ImGui::IsWindowAppearing() ) {
		RefreshDemoBrowser();
		yolodemo = false;
	}

	DemoBrowserFrame();

	ImGui::Checkbox( "Try to force load demos from old versions. Comes with no warranty", &yolodemo );

	ImGui::Columns( 5, "demobrowser", false );

	ImGui::Text( "Filename" );
	ImGui::NextColumn();
	ImGui::Text( "Server" );
	ImGui::NextColumn();
	ImGui::Text( "Map" );
	ImGui::NextColumn();
	ImGui::Text( "Date" );
	ImGui::NextColumn();
	ImGui::Text( "Game version" );
	ImGui::NextColumn();

	ImGui::Columns( 1 );
	ImGui::BeginChild( "demos" );
	ImGui::Columns( 5 );

	for( const DemoBrowserEntry & demo : GetDemoBrowserEntries() ) {
		bool clicked = ImGui::Selectable( demo.path, false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick );
		ImGui::NextColumn();
		ImGui::Text( "%s", demo.server );
		ImGui::NextColumn();
		ImGui::Text( "%s", demo.map );
		ImGui::NextColumn();
		ImGui::Text( "%s", demo.date );
		ImGui::NextColumn();

		bool old_version = !StrEqual( demo.version, APP_VERSION );
		ImGui::PushStyleColor( ImGuiCol_Text, old_version ? diesel_red.linear : diesel_green.linear );
		ImGui::Text( "%s", demo.version );
		ImGui::NextColumn();
		ImGui::PopStyleColor();

		if( clicked && ImGui::IsMouseDoubleClicked( 0 ) ) {
			const char * cmd = yolodemo ? "yolodemo" : "demo";
			Cmd_Execute( &temp, "{} \"{}\"", cmd, demo.path );
		}
	}

	ImGui::Columns( 1 );
	ImGui::EndChild();
}

static void CreateServer( bool gladiator ) {
	TempAllocator temp = cls.frame_arena.temp();

	CvarTextbox( "Server name", "sv_hostname", 128 );
	if( !gladiator ) {
		SettingLabel( "Map" );
	}
	Span< const char > map_name = gladiator ? "gladiator" : SelectableMapList( false );
	CvarCheckbox( "Public", "sv_public" );

	if( ImGui::Button( "Create server" ) ) {
		Cmd_Execute( &temp, "map \"{}\"", map_name );
	}
	else if( ImGui::Shortcut( ImGuiKey_Escape ) ) {
		menu_state = MenuState_ServerBrowser;
	}
}

static void MainMenuHazardTape( const Clay_BoundingBox & bounds, void * userdata ) {
	PoolHandle< Material > hazard = FindMaterial( "hud/tape_hazard_yellow" );
	Vec2 half_pixel = HalfPixelSize( hazard );
	float repetitions = ( bounds.width / bounds.height ) / ( TextureWidth( hazard ) / TextureHeight( hazard ) );
	float scroll = Sawtooth01( cls.monotonicTime, Seconds( 4 ) );
	float scale = bit_cast< double >( userdata );
	Vec2 tl = half_pixel + Vec2( scroll * scale, 0.0f );
	Vec2 br = ( 1.0f - half_pixel ) + Vec2( repetitions + scroll * scale, 0.0f );
	Draw2DBoxUV( bounds.x, bounds.y, bounds.width, bounds.height, tl, br, hazard );
}

static MinMax2 FromClayBounds( const Clay_BoundingBox & bounds ) {
	return MinMax2(
		Vec2( bounds.x, bounds.y ),
		Vec2( bounds.x + bounds.width, bounds.y + bounds.height )
	);
}

static void VersionAndCredits( const Clay_BoundingBox & bounds, void * userdata ) {
	const char * str = ( const char * ) APP_VERSION u8" \u00A9 AHA CHEERS";
	DrawFittedText( cls.fontBoldItalic, MakeSpan( str ), FromClayBounds( bounds ), XAlignment_Left, white.linear );

	if( ImGui::InvisibleButton( "credits", Vec2( bounds.width, bounds.height ) ) ) {
		ImGui::OpenPopup( "Credits" );
	}

	ImGuiWindowFlags credits_flags = ( ImGuiWindowFlags_NoDecoration & ~ImGuiWindowFlags_NoTitleBar ) | ImGuiWindowFlags_NoMove;
	if( ImGui::BeginPopupModal( "Credits", NULL, credits_flags ) ) {
		ImGui::Text( "Dexter - programming" );
		ImGui::Text( "general adnic - voice acting" );
		ImGui::Text( "goochie - art & programming" );
		ImGui::Text( "MikeJS - programming" );
		ImGui::Text( "MSC - programming & art" );
		ImGui::Text( "Obani - music & fx & programming" );
		ImGui::Text( "Rhodanathema - art" );
		ImGui::Separator();
		ImGui::Text( "jwzr - medical research" );
		ImGui::Text( "naxeron - chief propagandist" );
		ImGui::Text( "zmiles - american cultural advisor" );
		ImGui::Separator();
		ImGui::Text( "Special thanks to the Warsow team except for slk and MWAGA" );
		ImGui::Spacing();

		if( ImGui::Button( "Close" ) ) {
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}

struct MainMenuCategory {
	StringHash icon_path;
	Span< const char > name;
	MenuState state;
	Vec4 bg_color;
	Vec2 pos;
	bool is_enabled;
};

static constexpr MainMenuCategory categories[] = {
	{ "hud/locker", "LOCKER", MenuState_Locker, diesel_grey.linear, Vec2( 0.0f, 0.075f ), true },
	{ "hud/settings", "SETTINGS", MenuState_Settings, diesel_yellow.linear, Vec2( 0.425f, 0.125f ), true },
	{ "hud/extras", "EXTRAS", MenuState_Extras, diesel_grey.linear, Vec2( 0.85f, 0.05f ), true },
	{ "hud/bomb", "PLAY", MenuState_ServerBrowser, diesel_green.linear, Vec2( 0.2f, 0.35f ), true },
	{ "hud/gladiator", "RANKED", MenuState_Ranked, diesel_green.linear, Vec2( 0.55f, 0.45f ), true },
	{ "hud/career", "CAREER", MenuState_Career, diesel_grey.linear, Vec2( 0.75f, 0.35f ), true },
	{ "hud/license", "LICENSE", MenuState_License, white.linear, Vec2( 0.1f, 0.75f ), true },
	{ "hud/replays", "REPLAYS", MenuState_Replays, diesel_yellow.linear, Vec2( 0.375, 0.675f ), true },
	{ "hud/exit", "EXIT", MenuState_Exit, diesel_red.linear, Vec2( 0.8f, 0.7f ), true },
};

struct MainSectionButtonData {
	PoolHandle< Material > icon;
	Span< const char > name;
	Vec4 bg_color;
	MenuState state;
};

static constexpr float MAIN_MENU_SIZE_WIDTH = 0.325f;
static constexpr float MAIN_MENU_BAR_HEIGHT = 0.08f;
static constexpr float MAIN_MENU_BAR_HAZARD_HEIGHT = 0.035f;

static void DrawShadowedSquare( size_t posX, size_t posY, float size, const Vec4 & bg_color ) {
	const float shadow_offset = size * 0.075f;
	//const float border_size = size * 0.075f;

	Draw2DBox(
		posX + shadow_offset /*- border_size * 0.5f*/, posY + shadow_offset /*- border_size * 0.5f*/,
		size/* + border_size */, size/* + border_size */,
		cls.white_material, dark.linear );

	/*Draw2DBox(
		posX - border_size * 0.5f, posY - border_size * 0.5f,
		size + border_size, size + border_size,
		cls.white_material, dark.linear );*/

	Draw2DBox(
		posX, posY,
		size, size,
		cls.white_material, bg_color );
}

static void DrawSectionIcon( PoolHandle< Material > icon, size_t posX, size_t posY, float size, const Vec4 & bg_color ) {
	DrawShadowedSquare( posX, posY, size, bg_color );

	Draw2DBox(
		posX, posY,
		size, size,
		icon, dark.linear );
}

static void MainMenu_NotImplemented() {
	ImGui::Text("Not implemented");
}

static void SubMenuWindow() {
	CLAY( {
		.layout = {
			.sizing = { CLAY_SIZING_PERCENT( 1.0f ), CLAY_SIZING_PERCENT( 1.0f ) },
			.layoutDirection = CLAY_TOP_TO_BOTTOM
		}
	} ) {
		ClayVerticalSpacing( CLAY_SIZING_GROW() );

		CLAY( {
			.layout = { .sizing = { CLAY_SIZING_PERCENT( 1.0f ), CLAY_SIZING_PERCENT( 0.9f ) } }
		} ) {
			ClayHorizontalSpacing( CLAY_SIZING_GROW() );

			CLAY( {
				.id = CLAY_ID_LOCAL( "Submenu" ),
				.layout = {
					.sizing = { CLAY_SIZING_PERCENT( 0.9f ), CLAY_SIZING_PERCENT( 1.0f ) },
					.layoutDirection = CLAY_LEFT_TO_RIGHT
				}
			} ) {
				CLAY( {
					.layout = {
						.sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
						.layoutDirection = CLAY_TOP_TO_BOTTOM,
					},
					.custom = { ClayImGui( MainMenuBackground ) }
				} ) {
					CLAY( {
						.id = CLAY_ID_LOCAL( "submenu top bar" ),
						.layout = { .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_PERCENT( 0.15f ) } },
						.custom = { ClayImGui([]( const Clay_BoundingBox & bounds, void * userdata ) {
							const float offsetPos = bounds.height * 0.15f;
							const float offsetSize = offsetPos * 2.0f;
							const float offsetTextPos = bounds.height * 0.25f;
							const float offsetTextSize = offsetTextPos * 2.0f;

							// gradient
							ImGuiHorizontalGradient( Vec2( bounds.x, bounds.y ), Vec2( bounds.width / 2, bounds.height ), ui_dark.imu32, ui_diesel_grey.imu32 );
							ImGuiHorizontalGradient( Vec2( bounds.x + bounds.width / 2, bounds.y ), Vec2( bounds.width - bounds.width / 2, bounds.height ), ui_diesel_grey.imu32, ui_dark.imu32 );

							// section icon
							for( size_t i = 0; i < ARRAY_COUNT( categories ); ++i ) {
								if( categories[ i ].state == menu_state ) {
									DrawSectionIcon( FindMaterial( categories[ i ].icon_path ), bounds.x + offsetPos, bounds.y + offsetPos, bounds.height - offsetSize, categories[ i ].bg_color );
									DrawClayText( categories[ i ].name, {
										.textColor = ui_white.clay,
										.fontId = ClayFont_BoldItalic
									}, {
										.x = bounds.x + bounds.height + offsetTextPos,
										.y = bounds.y + offsetTextPos,
										.width = bounds.width - offsetTextSize - bounds.height * 2.0f,
										.height = bounds.height - offsetTextSize
									}, ClayTextShadow( black.linear, 8.0f ), XAlignment_Left );
									break;
								}
							}

							ClayButtonData * data = Clone( ClayAllocator(), ClayButtonData{
								"go back",
								[]( const Clay_BoundingBox & bounds, bool, void * userdata ) {
									const float textOffset = bounds.height * 0.15f;
									const float textOffsetSize = textOffset * 2.0f;

									DrawShadowedSquare( bounds.x, bounds.y, bounds.height, diesel_red.linear );
									DrawClayText( "X", {
										.textColor = ui_white.clay,
										.fontId = ClayFont_Bold
									}, {
										.x = bounds.x + textOffset,
										.y = bounds.y + textOffset,
										.width = bounds.width - textOffsetSize,
										.height = bounds.height - textOffsetSize
									}, ClayTextShadow( black.linear, 8.0f ), XAlignment_Center );
								},
								[]( const Clay_BoundingBox &, void * userdata ) {
									menu_state = MenuState_Main;
								},
								NULL
							} );

							// back button
							ClayButton<false>( {
								.x = bounds.x + bounds.width - bounds.height + offsetPos,
								.y = bounds.y + offsetPos,
								.width = bounds.height - offsetSize,
								.height = bounds.height - offsetSize
							}, data );

						}, NULL ) }
					} );

					if( menu_state == MenuState_Settings ) {
						Settings();
					} else {
						CLAY( {
							.layout = { .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() } },
							.custom = { ClayImGui([]( const Clay_BoundingBox & bounds, void * userdata ) {
								ImGui::PushID( menu_state );
								ImGui::BeginChild( "tmp old menu", Vec2( bounds.width, bounds.height ) );

								if( menu_state == MenuState_Locker ) {
									Locker();
								}
								else if( menu_state == MenuState_Replays ) {
									DemoBrowser();
								}
								else if( menu_state == MenuState_ServerBrowser ) {
									ServerBrowser();
								}
								else if( menu_state == MenuState_CreateServerGladiator ) {
									CreateServer( true );
								}
								else if( menu_state == MenuState_CreateServerBomb ) {
									CreateServer( false );
								}
								else {
									MainMenu_NotImplemented();
								}

								ImGui::EndChild();
								ImGui::PopID();
							} ) }
						} );
					}
				}
			}

			ClayHorizontalSpacing( CLAY_SIZING_GROW() );
		}

		ClayVerticalSpacing( CLAY_SIZING_GROW() );
	}
}

static void MainSectionButton( size_t idx, Vec2 pos, ClayButtonPressedCallback press ) {
	MainSectionButtonData * data = Clone( ClayAllocator(), MainSectionButtonData {
		.icon = FindMaterial( categories[ idx ].icon_path ),
		.name = categories[ idx ].name,
		.bg_color = categories[ idx ].bg_color,
		.state = categories[ idx ].state,
	} );

	float viewport_width = frame_static.viewport_width * (1.0f - MAIN_MENU_SIZE_WIDTH);
	float viewport_height = frame_static.viewport_height * (1.0f - (MAIN_MENU_BAR_HEIGHT + MAIN_MENU_BAR_HAZARD_HEIGHT) * 2.0f);
	float size = Min2( viewport_height, viewport_width ) * 0.15f;

	CLAY( {
		.layout = { .sizing = { .width = CLAY_SIZING_FIXED( size ), .height = CLAY_SIZING_FIXED( size ) } },
		.floating = {
			.offset = { pos.x * viewport_width, pos.y * viewport_height },
			.attachTo = CLAY_ATTACH_TO_PARENT
		},
		.custom = { ClayButtonCustom<false>( data->name, data,
			[] ( const Clay_BoundingBox & bounds, bool hovered, void * userdata ) {
				MainSectionButtonData * data = ( MainSectionButtonData * )userdata;

				constexpr float period = 2.0f;
				const float hover_factor = 1.0f + (!hovered ? 0.0f : sinf( ( ImGui::GetCurrentContext()->HoverItemDelayTimer / period ) * PI * 2.0f ) * 0.05f );
				const float size = bounds.width * hover_factor;
				const float font_size = size * 0.275f;

				DrawSectionIcon( data->icon, bounds.x, bounds.y, size, data->bg_color );

				DrawClayText( data->name, {
								.textColor = ui_white.clay,
								.fontId = ClayFont_BoldItalic,
							}, {
								.x = bounds.x + size * 0.5f - frame_static.viewport_width * 0.5f,
								.y = bounds.y + size * 1.25f,
								.width = float(frame_static.viewport_width),
								.height = font_size
							}, ClayTextShadow( black.linear, 8.0f ), XAlignment_Center );
			},
			press
		) }
	} );
}

static void MainMenu_Main() {
	for( size_t i = 0; i < ARRAY_COUNT( categories ); i++ ) {
		if( !categories[ i ].is_enabled )
			continue;

		MainSectionButton( i, categories[ i ].pos, []( const Clay_BoundingBox & bounds, void * userdata ) {
			MainSectionButtonData * d = ( MainSectionButtonData * )userdata;
			if( d->state == MenuState_Exit ) {
				TempAllocator temp = cls.frame_arena.temp();
				Cmd_Execute( &temp, "quit" );
			} else {
				menu_state = d->state;
			}
		} );
	}
}

// settings on top of a running game/demo. Clay runs our draw callbacks after the menu code has
// finished, so the ImGui window has to be opened and closed from callbacks like MainMenu does
static void SettingsOverlay() {
	ClayCustomElementConfig * begin = Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_Callback,
		.callback = {
			.f = []( const Clay_BoundingBox & bounds, void * userdata ) {
				if( !ImGui::IsWindowFocused( ImGuiFocusedFlags_AnyWindow ) ) {
					ImGui::SetNextWindowFocus();
				}

				ImGui::SetNextWindowPos( Vec2( 0.0f ) );
				ImGui::SetNextWindowSize( frame_static.viewport );
				ScopedStyle( ImGuiStyleVar_WindowPadding, Vec2( 0.0f ) );

				ImGui::Begin( "settings overlay", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_Interactive );
				ImGui::Dummy( frame_static.viewport );
			},
		},
	} );

	ClayCustomElementConfig * end = Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_Callback,
		.callback = {
			.f = []( const Clay_BoundingBox & bounds, void * userdata ) {
				// back to the menu we came from
				if( ImGui::Shortcut( ImGuiKey_Escape ) ) {
					menu_state = MenuState_Main;
				}
				ImGui::End();
			},
		},
	} );

	CLAY( {
		.id = CLAY_ID_LOCAL( "Settings overlay" ),
		.layout = {
			.sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
			.layoutDirection = CLAY_TOP_TO_BOTTOM,
		},
		.custom = { begin },
	} ) {
		SubMenuWindow();

		// same trick as MainMenu, the highest z index is drawn last
		CLAY( {
			.floating = { .zIndex = S16_MAX, .attachTo = CLAY_ATTACH_TO_PARENT },
			.custom = { end },
		} );
	}
}

static void MainMenu() {
	TempAllocator temp = cls.frame_arena.temp();

	ClayCustomElementConfig * clay_imgui_begin = Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_Callback,
		.callback = {
			.f = []( const Clay_BoundingBox & bounds, void * userdata ) {
				ImGui::SetNextWindowPos( Vec2( 0.0f ) );
				ImGui::SetNextWindowSize( frame_static.viewport );
				ScopedStyle( ImGuiStyleVar_WindowPadding, Vec2( 0.0f ) );

				ImGui::Begin( "mainmenu", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_Interactive );
				// NOTE(mike): needed to fix the ErrorCheckUsingSetCursorPosToExtendParentBoundaries assert
				ImGui::Dummy( frame_static.viewport );
			},
		},
	} );

	ClayCustomElementConfig * clay_imgui_end = Clone( ClayAllocator(), ClayCustomElementConfig {
		.type = ClayCustomElementType_Callback,
		.callback = {
			.f = []( const Clay_BoundingBox & bounds, void * userdata ) {
				ImGui::End();
			},
		},
	} );

	CLAY( {
		.id = CLAY_ID_LOCAL( "Background" ),
		.layout = {
			.sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_GROW() },
			.layoutDirection = CLAY_TOP_TO_BOTTOM,
		},
		.custom = { clay_imgui_begin },
	} ) {
		auto cdcdcd_custom = []( const Clay_BoundingBox & bounds, void * userdata ) {
			constexpr Span< const char > cd = "COCAINE DIESEL ";
			constexpr Vec4 color = Vec4( Vec3( 0.05f ), 1.0f );
			constexpr float padding = 0.1f;

			if( bounds.height == 0.0f )
				return;

			float scroll = Sawtooth01( cls.monotonicTime, Seconds( 25 ) );
			if( bit_cast< uintptr_t >( userdata ) != 0 ) {
				scroll = 1.0f - scroll;
			}

			MinMax2 text_bounds = TextVisualBounds( cls.fontBoldItalic, 1.0f, cd );
			float text_height = text_bounds.maxs.y - text_bounds.mins.y;
			float font_size = ( bounds.height / text_height ) * ( 1.0f - padding * 2.0f );
			float text_width = ( text_bounds.maxs.x - text_bounds.mins.x ) * font_size;
			int repetitions = 1 + checked_cast< int >( ceilf( bounds.width / text_width ) );

			for( int i = 0; i < repetitions; i++ ) {
				float x = bounds.x + ( i - scroll ) * text_width;
				DrawTextBaseline( cls.fontBoldItalic, font_size, cd, x, bounds.y + bounds.height * ( 1.0f - padding ), color );
			}
		};

		CLAY( {
			.id = CLAY_ID_LOCAL( "Top bar" ),
			.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( MAIN_MENU_BAR_HEIGHT ) } },
			.backgroundColor = ui_black.clay,
		} ) {
			CLAY( {
				.id = CLAY_ID_LOCAL( "Top CDCDCD" ),
				.layout = { .sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_GROW() } },
				.custom = { ClayImGui( cdcdcd_custom, bit_cast< void * >( uintptr_t( 0 ) ) ) },
			} );

			if( cl_devtools->integer ) {
				CLAY( {
					.id = CLAY_ID_LOCAL( "Dev tools" ),
					.layout = {
						.sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( 1.0f ) },
						.padding = CLAY_PADDING_ALL( u16( 8 * GetContentScale() ) ),
					},
					.floating = { .zIndex = 1, .attachTo = CLAY_ATTACH_TO_PARENT },
					.custom = { ClayImGui( []( const Clay_BoundingBox & bounds, void * userdata ) {
						if( ImGui::Button( "Model viewer" ) ) {
							uistate = UIState_DevTool;
							devtool_render_callback = DrawModelViewer;
						}
					} ) },
				} );
			}
		}

		CLAY( {
			.id = CLAY_ID_LOCAL( "Top hazard stripes" ),
			.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( MAIN_MENU_BAR_HAZARD_HEIGHT ) } },
			.custom = { ClayImGui( MainMenuHazardTape, bit_cast< void * >( -1.0 ) ) },
		} );

		ClayCustomElementConfig * nk_custom = ClayImGui( []( const Clay_BoundingBox & bounds, void * userdata ) {
			Draw2DBox( bounds.x, bounds.y, bounds.width, bounds.height, FindMaterial( "hud/nk" ) );
		} );

		CLAY( {
			.id = CLAY_ID_LOCAL( "Main" ),
			.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_GROW() } },
			.custom = { nk_custom },
		} ) {
			CLAY( {
				.id = CLAY_ID_LOCAL( "Sidebar" ),
				.layout = {
					.sizing = { .width = CLAY_SIZING_PERCENT( MAIN_MENU_SIZE_WIDTH ), .height = CLAY_SIZING_PERCENT( 1.0f ) },
					.padding = CLAY_PADDING_ALL( u16( 24.0f * GetContentScale() ) ),
					.layoutDirection = CLAY_TOP_TO_BOTTOM,
				},
			} ) {
				CLAY( {
					.id = CLAY_ID_LOCAL( "COCAINE" ),
					.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( 0.1f ) } },
					.custom = { ClayTextCustom( "COCAINE", { .textColor = ui_white.clay, .fontId = ClayFont_BoldItalic }, XAlignment_Left, ClayTextShadow( black.linear, 8.0f ) ) }
				} );

				ClayVerticalSpacing( CLAY_SIZING_FIXED( 4.0f * GetContentScale() ) );

				CLAY( {
					.id = CLAY_ID_LOCAL( "DIESEL" ),
					.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( 0.1f ) } },
					.custom = { ClayTextCustom( "DIESEL", { .textColor = ui_white.clay, .fontId = ClayFont_BoldItalic }, XAlignment_Left, ClayTextShadow( black.linear, 8.0f ) ) }
				} );

				ClayVerticalSpacing( CLAY_SIZING_FIXED( 8.0f * GetContentScale() ) );

				constexpr Span< const char > subtitles[] = {
					#include "subtitles.h"
				};

				RNG rng = NewRNG( cls.launch_day, 0 );
				Span< const char > subtitle = RandomElement( &rng, subtitles );
				Span< const char > full_subtitle = temp.sv( "THE{}{} GAME", subtitle == "" ? "" : " ", subtitle );

				CLAY( {
					.id = CLAY_ID_LOCAL( "Subtitle" ),
					.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( 0.025f ) } },
					.custom = { ClayTextCustom( full_subtitle, { .textColor = ui_white.clay, .fontId = ClayFont_BoldItalic }, XAlignment_Left, ClayTextShadow( black.linear, 8.0f ) ) }
				} );

				ClayVerticalSpacing( CLAY_SIZING_GROW() );

				CLAY( {
					.id = CLAY_ID_LOCAL( "Version" ),
					.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 0.4f ), .height = CLAY_SIZING_PERCENT( 0.025f ) } },
					.custom = { ClayImGui( VersionAndCredits ) },
				} );
			}

			CLAY ( {
				.id = CLAY_ID_LOCAL( "Menus" ),
				.layout = {
					.sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_PERCENT( 1.0f ) },
					.layoutDirection = CLAY_TOP_TO_BOTTOM
				},
			} ) {
				if( menu_state == MenuState_Main || menu_state == MenuState_Vote || menu_state == MenuState_Loadout ) {
					MainMenu_Main();
				} else {
					SubMenuWindow();
				}
			}
		}

		CLAY( {
			.id = CLAY_ID_LOCAL( "Bottom hazard stripes" ),
			.layout = { .sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( MAIN_MENU_BAR_HAZARD_HEIGHT ) } },
			.custom = { ClayImGui( MainMenuHazardTape, bit_cast< void * >( 1.0 ) ) },
		} );

		CLAY( {
			.id = CLAY_ID_LOCAL( "Bottom bar" ),
			.layout = {
				.sizing = { .width = CLAY_SIZING_PERCENT( 1.0f ), .height = CLAY_SIZING_PERCENT( MAIN_MENU_BAR_HEIGHT ) },
				.childAlignment = { CLAY_ALIGN_X_RIGHT, CLAY_ALIGN_Y_BOTTOM },
			},
			.backgroundColor = ui_black.clay,
		} ) {
			CLAY( {
				.id = CLAY_ID_LOCAL( "Bottom CDCDCD" ),
				.layout = { .sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_GROW() } },
				.floating = { .attachTo = CLAY_ATTACH_TO_PARENT },
				.custom = { ClayImGui( cdcdcd_custom, bit_cast< void * >( uintptr_t( 1 ) ) ) },
			} );
		}
	}

	CLAY( {
		.id = CLAY_ID_LOCAL( "ImGui::End" ),
		// NOTE(mike 2026115): clay sorts draws by z index, so this is a hack to make sure ImGui::End comes last
		// this assumes nobody clays after the menus... would be better to have a clay context for
		// the menus and another for the hud and just wrap ClaySubmitFrame in ImGui::Begin/End
		.floating = { .zIndex = S16_MAX, .attachTo = CLAY_ATTACH_TO_PARENT },
		.custom = { clay_imgui_end },
	} );
}

static void GameMenuButton( const char * label, const char * command, bool * clicked = NULL, int column = -1 ) {
	TempAllocator temp = cls.frame_arena.temp();

	ImVec2 size = ImVec2( -1, 0 );
	if( column != -1 ) {
		ImGuiStyle & style = ImGui::GetStyle();
		size = ImVec2( ImGui::GetColumnWidth( 0 ) - style.ItemSpacing.x, 0 );
	}

	if( ImGui::Button( label, size ) ) {
		Cmd_Execute( &temp, "{}", command );
		if( clicked != NULL )
			*clicked = true;
	}
}

static void SendLoadout() {
	TempAllocator temp = cls.frame_arena.temp();
	Cmd_Execute( &temp, "setloadout {}", loadout );
}

static const char * WeaponDescription( WeaponType weapon ) {
	switch( weapon ) {
		case Weapon_Leech: return "Claws. You get half of the damage back as health.";
		case Weapon_Yoyo: return "Goes out and comes back, cuts both ways. Hold fire to keep it spinning wherever you look.";
		case Weapon_Swapper: return "Hit someone and you two swap places. Good next to a cliff.";
		case Weapon_Magnet: return "Rips people off their feet towards you. If nobody is there it drags you to the wall instead.";
		case Weapon_Echo: return "Every shot leaves an echo behind that fires it again, twice, from where you were standing.";
		case Weapon_Haunt: return "Ghosts that fly through walls and lean towards people.";
		case Weapon_Pinball: return "Gets faster and hurts more every time it bounces.";
		case Weapon_Glue: return "Leaves sticky puddles. You can't run or jump in them.";
		case Weapon_Prism: return "A beam that bounces off walls 4 times. A straight shot tickles, a triple bank shot kills.";
		case Weapon_Boomerang: return "Comes back through walls and cuts on both trips. Catch it to throw again right away.";
		case Weapon_Meteor: return "Point at the floor. A second later a rock lands there.";
		case Weapon_Serpent: return "A rocket that flies wherever you are looking.";
		case Weapon_Splitter: return "One shot turns into two, then four, then eight.";
		case Weapon_Balloon: return "Tie a balloon to someone and watch them float off. It pops eventually.";
		case Weapon_Tesla: return "Lightning that finds people by itself and jumps to anyone near them.";
		case Weapon_Longshot: return "Scoped. Weak up close, does 100 from the other side of the map.";
		case Weapon_Orbit: return "Hold to spin up blades around you that cut people and block shots. Let go to throw all of them.";
		case Weapon_Voodoo: return "Stick a doll on someone. For 6 seconds they take most of the damage you take.";
		case Weapon_Leash: return "Ties people to the spot on a bit of elastic. Shoot a wall and it waits for someone to walk past.";
		case Weapon_Mousetrap: return "Leave them lying around. Hurts and holds whoever steps on it. 3 at a time.";
		case Weapon_Frog: return "Hops after people and blows up.";
		case Weapon_Bees: return "Bees.";
		case Weapon_Jackpot: return "Pull the lever. Coins, bombs, free health, nothing, or the jackpot.";
		case Weapon_Needle: return "Homing crystals. Stick 7 in the same person and they blow up.";
		case Weapon_Anvil: return "Lob an anvil. The further it falls the harder it hits, and it bounces everyone off the floor.";
		case Weapon_Cyclone: return "Slow orb that opens into a black hole, drags people in and then collapses.";
		case Weapon_Lance: return "Hold to charge, release for a beam that goes through everybody. Kicks hard enough to fly with.";
		case Weapon_Hammer: return "Shockwave swing. Knocks projectiles back at people and launches you off walls and floors.";
		default: return NULL;
	}
}

static const char * PerkDescription( PerkType perk ) {
	switch( perk ) {
		case Perk_Courier: return "Light and fast. Jump again in the air to double jump, ability 2 blinks you forward (2 charges).";
		case Perk_Bastion: return "Heavy and slow. Hold ability 2 for a shield, jump in the air to slam the ground.";
		default: return NULL;
	}
}

static bool LoadoutButton( Span< const char > label, Vec2 icon_size, PoolHandle< Material > icon, bool selected, const char * description = NULL ) {
	constexpr RGBA8 button_gray = RGBA8( 200, 200, 200, 255 );
	Vec2 start_pos = ImGui::GetCursorPos();
	ImGui::GetCursorPos();

	ImGui::PushID( label.begin(), label.end() );
	bool clicked = ImGui::InvisibleButton( "", ImVec2( -1, icon_size.y ) );
	ImGui::PopID();

	Vec2 half_pixel = HalfPixelSize( icon );
	Vec4 color = selected ? diesel_yellow.linear : ImGui::IsItemHovered() ? sRGBToLinear( button_gray ) : white.linear;

	if( description != NULL && ImGui::IsItemHovered() ) {
		ImGui::BeginTooltip();
		ImGui::PushTextWrapPos( ImGui::GetFontSize() * 18.0f );
		ImGui::TextUnformatted( description );
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}

	ImGui::SetCursorPos( start_pos );
	ImGui::Image( icon, icon_size, half_pixel, 1.0f - half_pixel, color, Vec4( 0.0f ) );
	ImGui::SameLine();
	ImGui::Dummy( ImVec2( icon_size.x * 0.2f, 0 ) );
	ImGui::SameLine();

	ImGui::PushStyleColor( ImGuiCol_Text, color );
	CenterTextY( label, icon_size.y );
	ImGui::PopStyleColor();

	return clicked;
}

static void InitCategory( const char * category_name, float padding ) {
	ImGui::TableNextColumn();

	ScopedColor( ImGuiCol_Text, diesel_yellow.linear );
	ScopedFont( cls.big_italic_font );
	ImGui::Text( "%s", category_name );
	ImGui::Dummy( ImVec2( 0, padding ) );
}

static void LoadoutCategory( const char * label, WeaponCategory category, Vec2 icon_size ) {
	TempAllocator temp = cls.frame_arena.temp();

	InitCategory( label, icon_size.y * 0.5 );

	for( WeaponType i = Weapon_None; i < Weapon_Count; i++ ) {
		const WeaponDef::Properties * def = GetWeaponDefProperties( i );
		if( def->category == category ) {
			PoolHandle< Material > icon = FindMaterial( cgs.media.shaderWeaponIcon[ i ] );
			if( LoadoutButton( ToUpperASCII( &temp, def->name ), icon_size, icon, loadout.weapons[ def->category ] == i, WeaponDescription( i ) ) ) {
				loadout.weapons[ def->category ] = i;
				SendLoadout();
			}
		}
	}
}

static void Perks( Vec2 icon_size ) {
	TempAllocator temp = cls.frame_arena.temp();

	InitCategory( "MINDSET", icon_size.y * 0.5 );

	for( PerkType i = PerkType( Perk_None + 1 ); i < Perk_Count; i++ ) {
		if( GetPerkDef( i )->disabled )
			continue;

		PoolHandle< Material > icon = FindMaterial( cgs.media.shaderPerkIcon[ i ] );
		if( LoadoutButton( ToUpperASCII( &temp, GetPerkDef( i )->name ), icon_size, icon, loadout.perk == i, PerkDescription( i ) ) ) {
			loadout.perk = i;
			SendLoadout();
		}
	}
}

static void Gadgets( Vec2 icon_size ) {
	TempAllocator temp = cls.frame_arena.temp();

	InitCategory( "GADGET", icon_size.y * 0.5 );

	for( GadgetType i = GadgetType( Gadget_None + 1 ); i < Gadget_Count; i++ ) {
		const GadgetDef * def = GetGadgetDef( i );
		PoolHandle< Material > icon = FindMaterial( cgs.media.shaderGadgetIcon[ i ] );
		if( LoadoutButton( ToUpperASCII( &temp, def->name ), icon_size, icon, loadout.gadget == i ) ) {
			loadout.gadget = GadgetType( i );
			SendLoadout();
		}
	}
}

ImGuiKey KeyToImGui( Key key );
static bool LoadoutMenu() {
	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	ScopedFont( cls.medium_italic_font );
	ScopedColor( ImGuiCol_WindowBg, IM_COL32( 0x1a, 0x1a, 0x1a, 255 ) );
	ScopedStyle( ImGuiStyleVar_WindowPadding, ImVec2( 0.0f, 0.0f ) );
	ScopedStyle( ImGuiStyleVar_FramePadding, ImVec2( 0.0f, 0.0f ) );

	ImGui::SetNextWindowPos( Vec2( 0, 0 ) );
	ImGui::SetNextWindowSize( displaySize );
	ImGui::Begin( "Loadout", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_Interactive );

	Vec2 icon_size = Vec2( displaySize.y * 0.055f );
	size_t title_height = displaySize.y * 0.075f;

	{
		ScopedColor( ImGuiCol_ChildBg, Vec4( 0.0f, 0.0f, 0.0f, 1.0f ) );
		ScopedChild( "loadout title", ImVec2( -1, title_height ) );

		ImGui::Dummy( ImVec2( displaySize.x * 0.02f, 0.0f ) );
		ImGui::SameLine();

		ImGui::PushFont( cls.large_italic_font );
		CenterTextY( "PICK A LIFESTYLE...", title_height );
		ImGui::PopFont();

		ImGui::SameLine();

		ScopedColor( ImGuiCol_Button, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );
		ScopedColor( ImGuiCol_ButtonHovered, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );
		ScopedColor( ImGuiCol_ButtonActive, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );

		ImGui::SetCursorPos( ImVec2( displaySize.x - title_height, 0.0f ) );

		PoolHandle< Material > icon = FindMaterial( "textures/sprays/peekatyou" );
		Vec2 half_pixel = HalfPixelSize( icon );
		if( ImGui::ImageButton( "random", icon, ImVec2( title_height, title_height ), half_pixel, 1.0f - half_pixel, Vec4( 0.0f ), Vec4( 1.0f ) ) ) {
			for( WeaponCategory category = WeaponCategory( 0 ); category < WeaponCategory_Count; category++ ) {
				do {
					loadout.weapons[ category ] = WeaponType( RandomUniform( &cls.rng, Weapon_None + 1, Weapon_Count ) );
				} while( GetWeaponDefProperties( loadout.weapons[ category ] )->category != category );
			}

			loadout.gadget = GadgetType( RandomUniform( &cls.rng, Gadget_None + 1, Gadget_Count ) );

			do {
				loadout.perk = PerkType( RandomUniform( &cls.rng, Perk_None + 1, Perk_Count ) );
			} while( GetPerkDef( loadout.perk )->disabled );

			SendLoadout();
		}
	}

	ScopedStyle( ImGuiStyleVar_ItemSpacing, Vec2( 0.0f ) );

	ImGui::Dummy( ImVec2( 0.0f, displaySize.x * 0.01f ) );
	ImGui::Dummy( ImVec2( displaySize.x * 0.06f, 0.0f ) );
	ImGui::SameLine();

	ImGui::BeginTable( "loadoutmenu", 7 );
	ImGui::NextColumn();

	Perks( icon_size );
	LoadoutCategory( "PRIMARY", WeaponCategory_Primary, icon_size );
	LoadoutCategory( "SECONDARY", WeaponCategory_Secondary, icon_size );
	LoadoutCategory( "BACKUP", WeaponCategory_Backup, icon_size );
	Gadgets( icon_size );
	LoadoutCategory( "SPECIAL", WeaponCategory_Special, icon_size );
	LoadoutCategory( "MELEE", WeaponCategory_Melee, icon_size );

	ImGui::EndTable();

	bool should_close = false;
	{
		constexpr auto PrintMoveText = []( Span< const char > text, ImVec2 & textPos ) {
			textPos.x -= ImGui::CalcTextSize( text ).x;
			ImGui::SetCursorPos( textPos );
			ImGui::Text( text );
		};

		constexpr auto PrintMoveImage = []( PoolHandle< Material > icon, size_t icon_size, ImVec2 & imgPos, ImVec4 color ) {
			Vec2 half_pixel = HalfPixelSize( icon );
			imgPos.x -= icon_size;
			ImGui::SetCursorPos( imgPos );
			ImGui::Image( icon, ImVec2(icon_size, icon_size), half_pixel, 1.0f - half_pixel, color, Vec4( 0.0f ) );
		};

		ImGui::SetNextWindowPos( ImVec2( 0, displaySize.y - title_height ) );
		ScopedColor( ImGuiCol_ChildBg, Vec4( 0.0f, 0.0f, 0.0f, 1.0f ) );
		ScopedChild( "loadout bottom", ImVec2( -1, title_height ) );
		ScopedFont( cls.large_italic_font );

		ScopedColor( ImGuiCol_Button, Vec4( 0.0f ) );
		ScopedColor( ImGuiCol_ButtonActive, Vec4( 0.0f ) );
		ScopedColor( ImGuiCol_ButtonHovered, Vec4( 0.0f ) );

		const char * imdone = " I'M DONE";
		ImVec2 textSize = ImGui::CalcTextSize( imdone );
		ImVec2 textPos = ImVec2( displaySize.x - textSize.x * 1.1f, (title_height - textSize.y) * 0.5f );
		ImGui::SetCursorPos( textPos );

		ImGui::PushID( imdone );
		should_close = ImGui::InvisibleButton( "", textSize );
		ImGui::PopID();

		textPos.x += textSize.x;
		ImGui::PushStyleColor( ImGuiCol_Text, ImGui::IsItemHovered() ? diesel_yellow.linear : white.linear );
		PrintMoveText( MakeSpan( imdone ), textPos );
		ImGui::PopStyleColor();

		textPos.y = 0;
		PrintMoveImage( FindMaterial( "hud/icons/clickme" ), title_height, textPos, white.linear );
		textPos.y = (title_height - textSize.y) * 0.5f;
		PrintMoveText( "AND ", textPos );

		textPos.y = (title_height - icon_size.y) * 0.5f;
		PrintMoveImage( FindMaterial( cgs.media.shaderWeaponIcon[ loadout.weapons[ WeaponCategory_Melee ] ] ), icon_size.y, textPos, diesel_yellow.linear );
		PrintMoveImage( FindMaterial( cgs.media.shaderGadgetIcon[ loadout.gadget ] ), icon_size.y, textPos, diesel_yellow.linear );
		PrintMoveImage( FindMaterial( cgs.media.shaderWeaponIcon[ loadout.weapons[ WeaponCategory_Backup ] ] ), icon_size.y, textPos, diesel_yellow.linear );
		PrintMoveImage( FindMaterial( cgs.media.shaderWeaponIcon[ loadout.weapons[ WeaponCategory_Secondary ] ] ), icon_size.y, textPos, diesel_yellow.linear );
		PrintMoveImage( FindMaterial( cgs.media.shaderWeaponIcon[ loadout.weapons[ WeaponCategory_Primary ] ] ), icon_size.y, textPos, diesel_yellow.linear );
		PrintMoveImage( FindMaterial( cgs.media.shaderPerkIcon[ loadout.perk ] ), icon_size.y, textPos, diesel_yellow.linear );
		textPos.y = (title_height - textSize.y) * 0.5f;

		Span< const char > playerName = PlayerName( cg.predictedPlayerState.playerNum );
		ImVec2 playerTextSize = ImGui::CalcTextSize( playerName );

		float predictedPos = textPos.x - ImGui::CalcTextSize( " AND I'M " ).x - ImGui::CalcTextSize( "I AM " ).x * 2.0f - playerTextSize.x;
		float letterWidth = playerTextSize.x / playerName.n;
		int excessLetters = Max2(3.0f, -predictedPos / letterWidth); //the excess is the negative part

		if( predictedPos > 0.0f || excessLetters < playerName.n ) { //don't print name if the window is too small
			PrintMoveText( " AND I'M ", textPos );

			ScopedColor( ImGuiCol_Text, diesel_yellow.linear );
			if( predictedPos <= 0.0f ) {
				PrintMoveText( "...", textPos );
				PrintMoveText( playerName.slice( 0, playerName.n - excessLetters ), textPos );
			} else {
				PrintMoveText( playerName, textPos );
			}
		}

		PrintMoveText( "I AM ", textPos );
	}

	Optional< Key > key1, key2;
	GetKeyBindsForCommand( "loadoutmenu", &key1, &key2 );

	return should_close || ( key1.exists && ImGui::Shortcut( KeyToImGui( key1.value ) ) ) || ( key2.exists && ImGui::Shortcut( KeyToImGui( key2.value ) ) );
}

/*static void VoteMenu() {

}*/

static void GameMenu() {
	if( menu_state == MenuState_Settings ) {
		SettingsOverlay();
		return;
	}

	TempAllocator temp = cls.frame_arena.temp();

	bool spectating = cg.predictedPlayerState.real_team == Team_None;
	bool ready = false;

	if( client_gs.gameState.match_state <= MatchState_Warmup ) {
		ready = cg.predictedPlayerState.ready;
	}
	else if( client_gs.gameState.match_state == MatchState_Countdown ) {
		ready = true;
	}

	ScopedColor( ImGuiCol_WindowBg, IM_COL32( 0x1a, 0x1a, 0x1a, 225 ) );
	bool should_close = false;

	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	/*
	 * bad hack to fix being able to click outside of the ingame menus and
	 * breaking the escape to close hotkey
	 *
	 * unconditionally setting focus breaks stuff like dropdown menus so do
	 * this instead
	 */
	if( !ImGui::IsWindowFocused( ImGuiFocusedFlags_AnyWindow ) ) {
		ImGui::SetNextWindowFocus();
	}

	if( menu_state == MenuState_Loadout ) {
		if( LoadoutMenu() ) {
			should_close = true;
		}
	}
	else if( menu_state == MenuState_Vote ) {
		ImGui::SetNextWindowPos( displaySize * 0.5f, ImGuiCond_Always, ImVec2( 0.5f, 0.5f ) );
		ImGui::SetNextWindowSize( ImVec2( displaySize.x * 0.5f, -1 ) );
		ImGui::Begin( "votemap", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_Interactive );

		static int e = 0;
		ImGui::Columns( 2, NULL, false );
		ImGui::RadioButton( "Start match", &e, 0 );
		ImGui::RadioButton( "Change map", &e, 1 );
		ImGui::RadioButton( "Spectate", &e, 2 );
		ImGui::RadioButton( "Kick", &e, 3 );

		ImGui::NextColumn();

		Span< const char > vote;
		Span< const char > arg;
		if( e == 0 ) {
			vote = "start";
			arg = "";
		} else if( e == 1 ) {
			vote = "map";
			arg = SelectableMapList( true );
		} else {
			vote = e == 2 ? "spectate"_sp : "kick"_sp;
			arg = SelectablePlayerList();
		}

		ImGui::Columns( 1 );
		GameMenuButton( "Start vote", temp( "callvote {} {}", vote, arg ), &should_close );
	}
	else if( menu_state == MenuState_DevColorCorrection ) {
		ImGui::SetNextWindowPos( ImVec2() );
		ImGui::SetNextWindowSize( frame_static.viewport );

		ImGui::Begin( "mainmenu", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_Interactive );

		CvarSliderFloat( "Exposure", "exposure", 0.0, 1.0 );
		CvarSliderFloat( "Gamma", "gamma", 0.0, 1.0 );
		CvarSliderFloat( "Brightness", "brightness", 0.0, 5.0 );
		CvarSliderFloat( "Contrast", "contrast", 0.0, 5.0 );
		CvarSliderFloat( "Saturation", "saturation", 0.0, 5.0 );
	} else {
		ImGui::SetNextWindowPos( displaySize * 0.5f, 0, Vec2( 0.5f ) );
		ImGui::SetNextWindowSize( ImVec2( 500, 0 ) * GetContentScale() );
		ImGui::Begin( "gamemenu", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_Interactive );
		ImGuiStyle & style = ImGui::GetStyle();
		const double half = ImGui::GetWindowWidth() / 2 - style.ItemSpacing.x - style.ItemInnerSpacing.x;

		if( cl_devtools->integer ) {
			if( ImGui::Button( "Color correction", ImVec2( -1, 0 ) ) ) {
				menu_state = MenuState_DevColorCorrection;
			}
		}

		if( spectating ) {
			GameMenuButton( "Join Game", "join", &should_close );
			ImGui::Columns( 1 );
		}
		else {
			if( client_gs.gameState.match_state <= MatchState_Countdown ) {
				ScopedColor( ImGuiCol_Text, ready ? diesel_red.linear : diesel_green.linear );
				GameMenuButton( ready ? "Unready" : "Ready", "toggleready", &should_close );
			}

			GameMenuButton( "Spectate", "spectate", &should_close );
			GameMenuButton( "Change weapons", "loadoutmenu", &should_close );
		}

		if( ImGui::Button( "Start a vote", ImVec2( -1, 0 ) ) ) {
			menu_state = MenuState_Vote;
		}

		if( ImGui::Button( "Settings", ImVec2( -1, 0 ) ) ) {
			menu_state = MenuState_Settings;
			settings_state = SettingsState_General;
			reset_video_settings = true;
		}

		ImGui::Columns( 2, NULL, false );
		ImGui::SetColumnWidth( 0, half );
		ImGui::SetColumnWidth( 1, half );

		GameMenuButton( "Disconnect", "disconnect", NULL, 0 );
		ImGui::NextColumn();
		GameMenuButton( "Exit game", "quit", &should_close, 1 );
		ImGui::NextColumn();

		ImGui::Columns( 1 );
	}

	if( ImGui::Shortcut( ImGuiKey_Escape ) || should_close ) {
		uistate = UIState_Hidden;
	}

	ImGui::End();
}

static void DemoMenu() {
	ScopedColor( ImGuiCol_WindowBg, IM_COL32( 0x1a, 0x1a, 0x1a, 192 ) );
	bool should_close = false;

	// the X button in the settings frame resets menu_state
	if( demomenu_state == DemoMenuState_Settings && menu_state != MenuState_Settings ) {
		demomenu_state = DemoMenuState_Menu;
	}

	if( demomenu_state == DemoMenuState_Settings ) {
		SettingsOverlay();
		return;
	}

	ImVec2 pos = ImGui::GetIO().DisplaySize;
	pos.x *= 0.5f;
	pos.y *= 0.8f;
	if( demomenu_state == DemoMenuState_Menu ) {
		ImGui::SetNextWindowPos( pos, ImGuiCond_Always, ImVec2( 0.5f, 0.5f ) );
		ImGui::SetNextWindowSize( ImVec2( 600, 0 ) );
		ImGui::Begin( "demomenu", WindowZOrder_Menu, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_Interactive );

		ImGuiStyle & style = ImGui::GetStyle();
		const double half = ImGui::GetWindowWidth() / 2 - style.ItemSpacing.x - style.ItemInnerSpacing.x;

		GameMenuButton( CL_DemoPaused() ? "Play" : "Pause", "demopause" );

		ImGui::Columns( 2, NULL, false );
		ImGui::SetColumnWidth( 0, half );
		ImGui::SetColumnWidth( 1, half );

		GameMenuButton( "-15s", "demojump -15", NULL, 0 );
		ImGui::NextColumn();
		GameMenuButton( "+15s", "demojump +15", NULL, 1 );
		ImGui::NextColumn();
		if( Cvar_Bool( "cg_draw2D" ) ) {
			GameMenuButton( "Show HUD", "cg_draw2D 1", NULL, 1 );
		} else {
			GameMenuButton( "Hide HUD", "cg_draw2D 0", NULL, 1 );
		}

		ImGui::Columns( 1, NULL, false );

		if( ImGui::Button( "Settings", ImVec2( -1, 0 ) ) ) {
			demomenu_state = DemoMenuState_Settings;
			menu_state = MenuState_Settings;
			settings_state = SettingsState_General;
			reset_video_settings = true;
		}

		GameMenuButton( "Disconnect to main menu", "disconnect", NULL );
		GameMenuButton( "Exit to desktop", "quit", &should_close );
	}

	if( ImGui::Shortcut( ImGuiKey_Escape ) || should_close ) {
		uistate = UIState_Hidden;
	}

	ImGui::End();
}

void UI_Refresh() {
	TracyZoneScoped;

	if( uistate == UIState_DevTool ) {
		devtool_cleanup_callback = devtool_render_callback();
	}
	else if( devtool_cleanup_callback != NULL ) {
		devtool_cleanup_callback();
		devtool_render_callback = NULL;
		devtool_cleanup_callback = NULL;
	}

	SwitchToClayMenuContext();
	defer { SwitchToClayHUDContext(); };

	// PanelTest.cmd: flick through every settings page then quit
	static const bool settings_smoke_test = getenv( "DIESEL_SETTINGS_SMOKE" ) != NULL;
	static int settings_smoke_frame = 0;
	if( settings_smoke_test && uistate == UIState_MainMenu && settings_smoke_frame < 100 ) {
		menu_state = MenuState_Settings;
		settings_state = SettingsState( settings_smoke_frame / 20 );
		settings_smoke_frame++;
		if( settings_smoke_frame == 100 ) {
			Com_Printf( "Settings test complete\n" );
			Com_DeferQuit();
		}
	}

	if( uistate == UIState_GameMenu ) {
		GameMenu();
	}

	if( uistate == UIState_DemoMenu ) {
		DemoMenu();
	}

	if( uistate == UIState_MainMenu ) {
		MainMenu();
	}

	if( uistate == UIState_Connecting ) {
		ImGui::SetNextWindowPos( ImVec2() );
		ImGui::SetNextWindowSize( ImVec2( frame_static.viewport_width, frame_static.viewport_height ) );
		ImGui::Begin( "mainmenu", WindowZOrder_Menu, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration );

		constexpr Span< const char > connecting = "Connecting...";
		ImGui::PushFont( cls.large_font );
		ImGui::SetCursorPos( 0.5f * ( ImGui::GetContentRegionAvail() - ImGui::CalcTextSize( connecting ) ) );
		ImGui::Text( connecting );
		ImGui::PopFont();

		ImGui::End();
	}

	Con_Draw();
}

void UI_ShowConnectingScreen() {
	uistate = UIState_Connecting;
}

void UI_ShowMainMenu() {
	uistate = UIState_MainMenu;
	menu_state = MenuState_Main;
	StartMenuMusic();
	Refresh();
}

void UI_ShowGameMenu() {
	// so the menu doesn't instantly close
	ImGui::GetIO().AddKeyEvent( ImGuiKey_Escape, false );

	uistate = UIState_GameMenu;
	menu_state = MenuState_Main;
}

void UI_ShowDemoMenu() {
	// so the menu doesn't instantly close
	ImGui::GetIO().AddKeyEvent( ImGuiKey_Escape, false );

	uistate = UIState_DemoMenu;
	demomenu_state = DemoMenuState_Menu;
}

void UI_HideMenu() {
	uistate = UIState_Hidden;
}

void UI_ShowLoadoutMenu( Loadout new_loadout ) {
	uistate = UIState_GameMenu;
	menu_state = MenuState_Loadout;
	loadout = new_loadout;
}
