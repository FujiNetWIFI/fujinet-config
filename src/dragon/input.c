#ifdef _CMOC_VERSION_

/**
 * Input routines
 */

#include <cmoc.h>
#include <coco.h>
#include "../input.h"
#include "../screen.h"
#include "../globals.h"
#include "mount_and_boot.h"
#include "strendswith.h"
#include "../key_codes.h"
#include "../hosts_and_devices.h"
#include "../select_file.h"
#include "../set_wifi.h"
#include "../select_slot.h"
#include "scroll.h"

unsigned char selected_network;
extern bool copy_mode;
extern unsigned char copy_host_slot;
unsigned short custom_numSectors;
unsigned short custom_sectorSize;
bool mounting = false;
extern unsigned short entry_timer;
extern HDSubState hd_subState;

#define JOY_CENTER   31
#define JOY_HALF     16
#define JOY_LOW_TH   (JOY_CENTER - JOY_HALF)
#define JOY_HIGH_TH  (JOY_CENTER + JOY_HALF)

#define JOY_REPEAT_DELAY     25
#define JOY_REPEAT_INTERVAL  6

/* Positions are ignored until a button is pressed at least once, so a
   floating (disconnected) analog stick can't produce phantom movement. */
static bool joy_right_selected = false;
static bool joy_left_selected = false;
static bool joy_btn_released = true;
static byte joy_last_dir = 0;
static word joy_next_repeat = 0;

/**
 * @brief this routine is needed because waitkey() and readline()
 *        always emit uppercase. argh!
 */
uint8_t input()
{
	char shift = false;
	char k;

	while (true)
	{
		k = inkey();

		if (isKeyPressed(KEY_PROBE_SHIFT, KEY_BIT_SHIFT))
		{
			shift = 0x00;
		}
		else
		{
			if (k > '@' && k < '[')
				shift = 0x20;
		}

		if (k)
			return k + shift;
	}
}

unsigned char input_ucase()
{
	return 0;
}

/* Bitmask: 1=up 2=down 4=left 8=right 16=btn1 32=btn2. */
static byte readJoystick(void)
{
	byte value = 0;
	bool lbtn1, lbtn2, rbtn1, rbtn2;
	byte h, v;

	byte buttons = readJoystickButtons();

	/* The enum in coco.h has the button masks wrong; use raw masks. */
	lbtn1 = (buttons & 0x02) == 0;
	lbtn2 = (buttons & 0x08) == 0;
	rbtn1 = (buttons & 0x01) == 0;
	rbtn2 = (buttons & 0x04) == 0;

	if (lbtn1 || lbtn2)
	{
		joy_left_selected = true;
		joy_right_selected = false;
	}
	else if (rbtn1 || rbtn2)
	{
		joy_right_selected = true;
		joy_left_selected = false;
	}

	if (!joy_left_selected && !joy_right_selected)
		return 0;

	{
		const byte *joy = readJoystickPositions();

		if (joy_left_selected)
		{
			h = joy[JOYSTK_LEFT_HORIZ];
			v = joy[JOYSTK_LEFT_VERT];
			if (lbtn1) value |= 16;
			if (lbtn2) value |= 32;
		}
		else
		{
			h = joy[JOYSTK_RIGHT_HORIZ];
			v = joy[JOYSTK_RIGHT_VERT];
			if (rbtn1) value |= 16;
			if (rbtn2) value |= 32;
		}

		if (v <= JOY_LOW_TH)  value |= 1;
		if (v >= JOY_HIGH_TH) value |= 2;
		if (h <= JOY_LOW_TH)  value |= 4;
		if (h >= JOY_HIGH_TH) value |= 8;
	}

	return value;
}

unsigned char input_handle_joystick(void)
{
	bool was_active = joy_left_selected || joy_right_selected;
	byte value = readJoystick();
	byte dir = value & 0x0F;
	byte btn = value & 0x30;

	if (btn)
	{
		if (joy_btn_released)
		{
			joy_btn_released = false;
			/* First press only activates the joystick; swallow it so the
			   wake-up press can't accidentally navigate. */
			if (!was_active)
				return 0;
			if (value & 16) return KEY_ENTER;
			if (value & 32) return KEY_BREAK;
		}
		return 0;
	}
	joy_btn_released = true;

	/* Left maps to parent-dir; right is unused. */
	if (dir & 1)  dir = 1;
	else if (dir & 2) dir = 2;
	else if (dir & 4) dir = 4;
	else { joy_last_dir = 0; return 0; }

	if (dir != joy_last_dir)
	{
		joy_last_dir = dir;
		joy_next_repeat = getTimer() + JOY_REPEAT_DELAY;
	}
	else if ((int)(getTimer() - joy_next_repeat) >= 0)
	{
		joy_next_repeat = getTimer() + JOY_REPEAT_INTERVAL;
	}
	else
	{
		return 0;
	}

	switch (dir)
	{
	case 1: return KEY_UP_ARROW;
	case 2: return KEY_DOWN_ARROW;
	case 4: return KEY_LEFT_ARROW;
	}
	return 0;
}

static byte waitkey_joystick(void)
{
	byte k;
	for (;;)
	{
		k = inkey();
		if (k)
			return k;
		k = input_handle_joystick();
		if (k)
			return k;
	}
}

// Old cursor position
char ox = -1;
char oy = -1;
char oc = 0;

void input_cursor(char x, char y)
{
	screen_put(x, y, 0xAF); // Blue cursor
}

#ifndef DRAGON
// SHIFT-0 toggles $011A between 0 (lowercase allowed) and nonzero (forced
// uppercase) -- same flag screen_init()/screen_end() save/restore. No
// Dragon equivalent address confirmed yet, so this is CoCo-only.
void input_case_indicator(void)
{
	byte case_flag;

	asm
	{
		lda $011A
		sta :case_flag
	}

	locate(24, 13);
	printf("case:%s", case_flag ? "ABC" : "abc");
}
#endif

void input_line(uint8_t x, uint8_t y, uint8_t unknown, char *c, uint8_t l, bool password)
{
	int o = strlen(c);
	char k = 0;
	char *b = c;

	locate(x, y);

	// Place string pointer at end of string
	while (*c)
	{
		putchar(*c);
		c++;
		x++;
		if (x > 31)
		{
			y++;
			x = 0;
		}
	}

	input_cursor(x, y);

	while (k != KEY_ENTER) // ENTER
	{
		locate(x, y);
		input_cursor(x, y);

		k = 0;
		while (!k)
		{
#ifndef DRAGON
			if (password)
			{
				input_case_indicator();
				locate(x, y);
			}
#endif
			k = inkey();
		}

		switch (k)
		{
		case KEY_LEFT_ARROW:
			if (c > b)
			{
				putchar(KEY_LEFT_ARROW);
				c--;
				x--;
				*c = 0;
			}
			break;
		case KEY_RIGHT_ARROW:
			if (*c)
			{
				c++;
				x++;
			}
			break;
		case KEY_ENTER: // Ignore it.
			break;
		case KEY_BREAK:
		case KEY_CLEAR:
			break;
		default:
			if (c - b >= l)
				break;
			if (password)
			{
				putchar('*');
			}
			else
			{
				putchar(k);
			}

			if (x > 31)
			{
				x = 0;
				y++;
			}
			else
				x++;

			*c = k;
			c++;
		}

		input_cursor(x, y);
	}
}

void input_line_set_wifi_custom(char *c)
{
  input_line(0, 15, 0, c, 32, false);
}

void input_line_set_wifi_password(char *c)
{
  input_line(0, 15, 0, c, 64, true);
}

void input_line_hosts_and_devices_host_slot(uint_fast8_t i, uint_fast8_t o, char *c)
{
	bar_clear(true);
	input_line(1, (unsigned char)i + 1, 0, c, 32, false);
}

void input_line_filter(char *c)
{
  input_line(0, 15, 0, c, 31, false);
}

unsigned char input_select_file_new_type(void)
{
	return 1; // We always wanna make a DSK
}

unsigned long input_select_file_new_size(unsigned char t)
{
	char c[16];

	memset(c, 0, sizeof(c));

	input_line(0, 15, 0, c, sizeof(c) - 1, false);

	return (long)atol(c);
}

unsigned long input_select_file_new_custom(void)
{
	return 0;
}

void input_select_file_new_name(char *c)
{
  input_line(0, 15, 0, c, NEW_NAME_SIZE - 5, false);

	if (!strendswith(c, ".dsk") && !strendswith(c, ".DSK"))
	{
		strcat(c, ".DSK");
	}
}

bool input_select_slot_build_eos_directory(void)
{
	return false;
}

void input_select_slot_build_eos_directory_label(char *c) {}

WSSubState input_set_wifi_select(void)
{
	char k = waitkey_joystick();

	switch (k)
	{
	case KEY_ENTER: // ENTER
		set_wifi_set_ssid(bar_get());
		return WS_PASSWORD;
	case 'H':
	case 'h':
		return WS_CUSTOM;
	case 'R':
	case 'r':
		return WS_SCAN;
	case 'S':
	case 's':
	    state = HOSTS_AND_DEVICES;
    	return WS_DONE;
	case KEY_UP_ARROW:
		bar_up();
		break;
	case KEY_DOWN_ARROW:
		bar_down();
		break;
	default:
		return WS_SELECT;
	}

	return WS_SELECT;
}

/**
 * Handle global console keys.
 */
unsigned char input_handle_console_keys(void)
{
	return 0;
}

HDSubState input_hosts_and_devices_hosts(void)
{
	locate(31, 14);

	char k = waitkey_joystick();

	switch (k)
	{
	case KEY_BREAK:
		return HD_DONE;
		break;
	case KEY_UP_ARROW: // up
		bar_up();
		break;
	case KEY_DOWN_ARROW: // down
		bar_down();
		break;
	case KEY_ENTER: // enter
		selected_host_slot = (unsigned char)bar_get();
		if (hostSlots[selected_host_slot][0] != 0)
		{
			strcpy((char *)selected_host_name, (char *)hostSlots[selected_host_slot]);
			state = SELECT_FILE;
			return HD_DONE;
		}
		else
			return HD_HOSTS;
	case KEY_LEFT_ARROW:
	case KEY_RIGHT_ARROW:
		return HD_DEVICES;
	case 'c':
	case 'C':
		state = SHOW_INFO;
		return HD_DONE;
	case 'e':
	case 'E':
		hosts_and_devices_edit_host_slot(bar_get());
		bar_clear(true);
		bar_jump(selected_host_slot);
		k = 0;
		return HD_HOSTS;
	case 'l':
  	case 'L':
    	mount_and_boot_lobby();
    	return HD_HOSTS;
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
		bar_clear(false);
		bar_jump(k - '1');

		break;
	}
	return HD_HOSTS;
}

HDSubState input_hosts_and_devices_devices(void)
{
	locate(31, 15);

	char k = waitkey_joystick();

	switch (k)
	{
	case 'C':
	case 'c':
		state = SHOW_INFO;
		return HD_DONE;
	case KEY_ENTER:
		if (select_file_image_dir((byte)bar_get()))
			return HD_DONE;
		break;
	case 'E':
	case 'e':
		hosts_and_devices_eject((byte)bar_get());
		break;
	case 'L':
  	case 'l':
    	mount_and_boot_lobby();
    	return HD_DEVICES;
	case 'R':
	case 'r':
		selected_device_slot = (byte)bar_get();
		hosts_and_devices_devices_set_mode(FUJI_DISK_MODE_READ);
		return HD_DEVICES;
	case 'W':
	case 'w':
		selected_device_slot = (byte)bar_get();
		hosts_and_devices_devices_set_mode(FUJI_DISK_MODE_WRITE);
		return HD_DEVICES;
	case KEY_BREAK:
		return HD_DONE;
	case KEY_UP_ARROW: // up
		bar_up();
		break;
	case KEY_DOWN_ARROW: // down
		bar_down();
		break;
	case KEY_CLEAR: // CLEAR
		return HD_CLEAR_ALL_DEVICES;
	case KEY_LEFT_ARROW:
	case KEY_RIGHT_ARROW:
		return HD_HOSTS;
	case KEY_0:
	case KEY_1:
	case KEY_2:
	case KEY_3:
		bar_clear(false);
		bar_jump(k - '0');
		break;
		/* default: */
		/*   locate(0,10); */
		/*   printf("%02x",k); */
		/*   break; */
	}
	return HD_DEVICES;
}

SFSubState input_select_file_choose(void)
{
	char k;
	unsigned entryType = 0;

	scroll_reset(true);

	locate(31, 15);

	while (true)
	{
		word now = getTimer();
    	k = inkey();
		if (!k)
			k = input_handle_joystick();

		switch (k)
		{
		case 'C':
		case 'c':
			scroll_reset(false);
			if (copy_mode == true)
			{
				return SF_DONE;
			}
			else
			{
				pos += bar_get();
				select_file_set_source_filename();
				copy_host_slot = selected_host_slot;
				return SF_COPY;
			}
			return SF_COPY;
		case 'F':
		case 'f':
			return SF_FILTER;
		case 'N':
		case 'n':
			return SF_NEW;
		case KEY_BREAK: // BREAK
			state = HOSTS_AND_DEVICES;
			return SF_DONE;
		case KEY_LEFT_ARROW: // LEFT
			return strcmp(path, "/") == 0 ? SF_CHOOSE : SF_DEVANCE_FOLDER;
		case KEY_RIGHT_ARROW: // RIGHT
		case KEY_ENTER:		  // ENTER
			pos += bar_get();
			entryType = select_file_entry_type();
			if (entryType == ENTRY_TYPE_FOLDER)
				return SF_ADVANCE_FOLDER;
			else if (entryType == ENTRY_TYPE_LINK)
				return SF_LINK;
			else
				return SF_DONE;
		case KEY_UP_ARROW: // up arrow
			scroll_reset(false);
			if ((bar_get() == 0) && (pos > 0))
				return SF_PREV_PAGE;
			else
			{
				/* long_entry_displayed=false; */
				entry_timer = ENTRY_TIMER_DUR;
				bar_up();
				select_display_long_filename();
				return SF_CHOOSE;
			}
		case KEY_SHIFT_UP_ARROW: // shifted up arrow
			scroll_reset(false);
			if (pos > 0)
				return SF_PREV_PAGE;
			break;
		case KEY_DOWN_ARROW: // down arrow
			scroll_reset(false);
			if ((bar_get() == 9) && (dir_eof == false))
				return SF_NEXT_PAGE;
			else
			{
				/* long_entry_displayed=false; */
				entry_timer = ENTRY_TIMER_DUR;
				bar_down();
				select_display_long_filename();
				return SF_CHOOSE;
			}
			break;
		case KEY_SHIFT_DOWN_ARROW: // shifted down arrow
			scroll_reset(false);
			if (dir_eof == false)
				return SF_NEXT_PAGE;
			break;
		}

		// Handle idle countdown + timed scroll
		if ((word)(now - lastTimer) >= SCROLL_DELAY_TICKS)
		{
			lastTimer = now;

			if (idleCounter > 0)
			{
				idleCounter--;
			}
			else
			{
				scroll_step();
			}
		}
	}

	return SF_CHOOSE;
}

SSSubState input_select_slot_choose(void)
{
	locate(31, 14);
	char c = waitkey_joystick();
	switch (c)
	{
	case KEY_BREAK: // BREAK
		state = HOSTS_AND_DEVICES;
		return SS_ABORT;
	case 'E':
		select_slot_eject((char)bar_get());
		break;
	case KEY_ENTER: // ENTER
	case 'R':
	case 'r':
		mode = FUJI_DISK_MODE_READ;
		selected_device_slot = (char)bar_get();
		// After New, path ends in the new name; select_file_new() saved the folder
		if (!create)
			strncpy(source_path, path, 224);
		old_pos = pos;
		return SS_DONE;
	case 'W':
	case 'w':
		mode = FUJI_DISK_MODE_WRITE;
		selected_device_slot = (char)bar_get();
		return SS_DONE;
	case KEY_UP_ARROW:
		bar_up();
		return SS_CHOOSE;
	case KEY_DOWN_ARROW:
		bar_down();
		return SS_CHOOSE;
	default:
		return SS_CHOOSE;
	}
	return SS_CHOOSE;
}

unsigned char input_select_slot_mode(char *mode)
{
	return 1;
}

/*
 *  Handle input for the "show info" screen.
 *
 *  'C' - Change SSID
 *  'R' - Reconnect WiFi
 *  Any other key - return to main hosts and devices screen
 *
 */
SISubState input_show_info(void)
{
	char c = waitkey_joystick();
	switch (c)
	{
	case 'c':
	case 'C':
		state = SET_WIFI;
		return SI_DONE;
	case 'r':
	case 'R':
		state = CONNECT_WIFI;
		return SI_DONE;
	default:
		state = HOSTS_AND_DEVICES;
		return SI_DONE;
	}

	return SI_SHOWINFO;
}

DHSubState input_destination_host_slot_choose(void)
{
	locate(31, 14);

	char k = waitkey_joystick();

	switch (k)
	{
	case KEY_BREAK:
		state = HOSTS_AND_DEVICES;
		return DH_ABORT;
	case KEY_UP_ARROW: // up
		bar_up();
		return DH_CHOOSE;
	case KEY_DOWN_ARROW: // down
		bar_down();
		return DH_CHOOSE;
	case KEY_ENTER: // enter
		selected_host_slot = (unsigned char)bar_get();
		copy_mode = true;
		strcpy((char *)selected_host_name, (char *)hostSlots[selected_host_slot]);
		return DH_DONE;
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
		bar_clear(false);
		bar_jump(k - '1');
		return DH_CHOOSE;
	default:
		return DH_CHOOSE;
	}
}

void set_device_slot_mode(unsigned char slot, unsigned char mode) {}

#endif /* _CMOC_VERSION_ */
