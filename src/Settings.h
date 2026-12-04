/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef SETTINGS_H
#define SETTINGS_H


#include <String.h>


// User preferences, stored as a flattened BMessage in
// ~/config/settings/BeMarkDown_settings.
class Settings {
public:
								Settings();

			status_t			Load();
			status_t			Save() const;

			// Empty string means "use the system language".
			const BString&		Language() const { return fLanguage; }
			void				SetLanguage(const char* language);

			// One of the EditorFontType values from Constants.h.
			int32				EditorFont() const { return fEditorFont; }
			void				SetEditorFont(int32 font);

			// Show the Markdown formatting while editing (View menu).
			bool				ShowFormatting() const
									{ return fShowFormatting; }
			void				SetShowFormatting(bool show)
									{ fShowFormatting = show; }

			// With formatting shown, hide the Markdown symbols.
			bool				HideMarkers() const { return fHideMarkers; }

			// Split view with the rendered Markdown on the right.
			bool				ShowPreview() const { return fShowPreview; }
			void				SetShowPreview(bool show)
									{ fShowPreview = show; }
			void				SetHideMarkers(bool hide)
									{ fHideMarkers = hide; }

private:
			BString				fLanguage;
			int32				fEditorFont;
			bool				fShowFormatting;
			bool				fHideMarkers;
			bool				fShowPreview;
};


#endif	// SETTINGS_H
