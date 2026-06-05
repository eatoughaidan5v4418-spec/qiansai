# RC522 User ID Mapping Plan

1. Add static regression assertions for UID index lookup, App current-user
   caching, getter API, and serial output.
2. Add `bsp_eeprom_find_uid_index()` while preserving the existing boolean
   lookup API.
3. Cache the one-based user ID in the App layer during registration and known
   card lookup.
4. Expose `app_get_current_user_id()` and print `UserN` in the main loop.
5. Run regression checks and a full warning-free firmware build.
