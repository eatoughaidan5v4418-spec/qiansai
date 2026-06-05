# RC522 User ID Mapping Design

## Goal

Assign user IDs to RFID cards in registration order. The first stored card is
User1, the second is User2, and so on. A known card restores its original user
ID when scanned again.

## Storage

Keep the existing EEPROM record format unchanged. The record index is the
stable user mapping:

- EEPROM index 0 -> User1
- EEPROM index 1 -> User2
- EEPROM index N -> User(N + 1)

## Interfaces

The BSP EEPROM layer exposes a UID lookup function that returns the matching
record index. The App layer stores the current user ID in RAM and exposes a
getter for later sensor-data association.

## Output

The main loop prints the user ID with the card UID:

```text
User1 Card: AB7F6406 [NEW - registered]
User1 Card: AB7F6406 [known]
```

## Compatibility

Existing EEPROM records remain valid. The already registered first card
automatically becomes User1.
