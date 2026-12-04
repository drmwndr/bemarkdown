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

private:
			BString				fLanguage;
};


#endif	// SETTINGS_H
