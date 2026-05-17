/*
 * ==========================================
 * SMART PARKING SYSTEM - Raylib GUI
 * ==========================================
 * Author: digitalguru3228
 * Language: C
 * Library: Raylib
 * Purpose: Interactive parking slot management with login,
 *          dashboard, parking map, vehicle tracking, and revenue
 *
 * Features:
 *  - User and Admin login system
 *  - Real-time parking slot status visualization
 *  - Vehicle entry/exit tracking
 *  - Automated fare calculation (1 Rupee per 10 seconds)
 *  - Persistent data storage
 *  - Revenue reporting
 * ==========================================
 */

#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ==========================================
 * CONFIGURATION AND CONSTANTS
 * ========================================== */
#define MAX_SLOTS 21
#define SIDEBAR_W 200
#define TOPBAR_H 60
#define MAX_PLATE_LEN 16
#define MAX_TYPE_LEN 16
#define MAX_PASS_LEN 16
#define MAX_MSG_LEN 64
#define MSG_DISPLAY_TIME 3.0f
#define FARE_PER_SECONDS 10.0f

/* ==========================================
 * ENUMERATIONS - Status and Page Types
 * ========================================== */
struct {
    int AVAIL, OCCUPIED, RESERVED, MINE;
} Status = {0, 1, 2, 3}; // Parking slot status enumeration

struct {
    int DASH, MAP, LIST, LOGIN;
} Page = {0, 1, 2, 3}; // Application page enumeration

/* ==========================================
 * DATA STRUCTURES
 * ========================================== */

/**
 * Slot: Represents a single parking slot
 * - rect: Screen position and dimensions
 * - status: Current state (AVAIL, OCCUPIED, RESERVED, MINE)
 * - plate: Vehicle registration plate number (e.g., "GJ01AB1234")
 * - type: Vehicle type (e.g., "2Wheeler", "4Wheeler")
 * - entry_t: Unix timestamp of vehicle entry (for fare calculation)
 */
typedef struct {
    Rectangle rect;    // Position and size on screen
    int status;        // Current slot status
    char plate[MAX_PLATE_LEN];
    char type[MAX_TYPE_LEN];
    long entry_t;      // Entry time in seconds since epoch
} Slot;

/* ==========================================
 * GLOBAL VARIABLES - Application State
 * ========================================== */

// Parking slot array: Contains all 21 parking slots with their state
Slot g_slots[MAX_SLOTS];

// UI and Authentication State
int g_page = Page.LOGIN;           // Current displayed page/screen
int g_role = -1;                   // User role: 0 = USER, 1 = ADMIN
int g_modal_idx = -1;              // Index of slot with open modal (-1 if none)
int g_login_focus = 0;             // Currently focused login field: 0 = username, 1 = password
int g_modal_focus = 0;             // Currently focused modal field: 0 = plate, 1 = type

// User Input Buffers
char g_user[MAX_PASS_LEN] = {0};   // Username input
char g_pass[MAX_PASS_LEN] = {0};   // Password input
char g_in_plate[MAX_PLATE_LEN] = {0};  // Vehicle plate input in modal
char g_in_type[MAX_TYPE_LEN] = {0};    // Vehicle type input in modal

// User Feedback and Revenue
char g_msg[MAX_MSG_LEN] = "Welcome";   // Message displayed to user
float g_msg_t = 0.0f;              // Message display timer (seconds remaining)
float g_revenue = 0.0f;            // Total revenue accumulated

/* ==========================================
 * COLOR PALETTE - UI Theme
 * ========================================== */

// Dark theme color scheme for modern UI appearance
Color C_BG = {10, 14, 20, 255};         // Background: Dark navy
Color C_PANEL = {20, 28, 42, 255};      // Panel: Slightly lighter navy
Color C_ACCENT = {0, 180, 255, 255};    // Accent: Bright cyan blue

// Status-specific colors (index corresponds to Status enum)
// Index 0: AVAIL = Green, 1: OCCUPIED = Orange, 2: RESERVED = Red, 3: MINE = Blue
Color C_STAT[] = {
    {0, 200, 80, 255},      // AVAIL: Green
    {240, 180, 0, 255},     // OCCUPIED: Orange
    {220, 50, 50, 255},     // RESERVED: Red
    {60, 120, 255, 255}     // MINE: Blue
};

/* ==========================================
 * FILE HANDLING - Data Persistence
 * ========================================== */

/**
 * Save(): Persists all parking slots and revenue to binary file
 * File: parking.dat (created in program directory)
 * Format: Binary (fast, compact, not human-readable)
 * 
 * Usage: Called after any slot status change or revenue update
 */
void Save(void) {
    FILE *f = fopen("parking.dat", "wb");
    if (f) {
        // Write all slots: array of Slot structures, MAX_SLOTS count
        fwrite(g_slots, sizeof(Slot), MAX_SLOTS, f);
        // Write accumulated revenue as 4-byte float
        fwrite(&g_revenue, 4, 1, f);
        fclose(f);
    }
}

/**
 * Load(): Restores parking slots and revenue from saved file
 * File: parking.dat
 * Handles: First-time run (no existing file) gracefully
 * 
 * Usage: Called once at startup in InitData()
 */
void Load(void) {
    FILE *f = fopen("parking.dat", "rb");
    if (f) {
        fread(g_slots, sizeof(Slot), MAX_SLOTS, f);
        fread(&g_revenue, 4, 1, f);
        fclose(f);
    }
    // If file doesn't exist, slots remain initialized with defaults
}

/**
 * LogHistory(): Appends vehicle exit record to history log
 * File: history.txt (human-readable text)
 * Format: Vehicle Plate | Fare Amount | Unix Timestamp
 * 
 * Usage: Called when admin releases a slot (vehicle exit)
 * Example: "Vehicle: GJ01AB1234 | Fare: Rs. 12.50 | Time: 1716345600"
 */
void LogHistory(const char *plate, float fare) {
    FILE *f = fopen("history.txt", "a"); // Append mode: adds to end without overwriting
    if (f) {
        fprintf(f, "Vehicle: %s | Fare: Rs. %.2f | Time: %ld\n",
                plate, fare, time(NULL));
        fclose(f);
    }
}

/* ==========================================
 * INITIALIZATION - Startup Setup
 * ========================================== */

/**
 * InitData(): Initializes parking slot grid layout
 * 
 * Grid Layout:
 *  - 11 slots in top row (S1 to S11)
 *  - 10 slots in bottom row (S12 to S21)
 *  - Horizontal spacing: 90 pixels between slots
 *  - Vertical gap between rows: 250 pixels
 *
 * Calls Load() to restore previous session data
 */
void InitData(void) {
    int startX = SIDEBAR_W + 50;
    int topY = TOPBAR_H + 50;
    int botY = TOPBAR_H + 300;
    
    for (int i = 0; i < MAX_SLOTS; i++) {
        // Calculate position: 11 slots per row, 90px horizontal spacing
        int x = startX + (i % 11) * 90;
        
        // Determine row: first 11 slots (0-10) go to top row, rest to bottom
        int y = (i < 11) ? topY : botY;
        
        // Initialize slot with position, available status, and empty data
        g_slots[i] = (Slot) {
            (Rectangle){x, y, 75, 100},
            Status.AVAIL,
            "",
            "",
            0
        };
    }
    
    Load(); // Restore saved state from previous session
}

/* ==========================================
 * MESSAGE SYSTEM - User Feedback
 * ========================================== */

/**
 * SetMsg(): Displays temporary feedback message to user
 * Message auto-disappears after MSG_DISPLAY_TIME seconds
 * 
 * Usage: SetMsg("Parking Confirmed");
 *        SetMsg("Invalid Credentials");
 *
 * @param m: Message string (max 63 characters)
 */
void SetMsg(const char *m) {
    strncpy(g_msg, m, MAX_MSG_LEN - 1);
    g_msg[MAX_MSG_LEN - 1] = '\0';  // Ensure null termination (buffer safety)
    g_msg_t = MSG_DISPLAY_TIME;     // Display for 3 seconds
}

/* ==========================================
 * UI FUNCTIONS - Screen Drawing and Input
 * ========================================== */

/**
 * DrawLogin(): Renders login screen with credentials input
 * 
 * Features:
 *  - Two input fields: Username and Password
 *  - Field focus indication (cyan border when focused)
 *  - Password masking (displays asterisks instead of actual text)
 *  - Interactive login button with hover effect
 *  - Keyboard input handling (characters, backspace, tab, enter)
 *
 * Default Credentials:
 *  - Admin: username="admin", password="admin"
 *  - User: username="user", password="user"
 */
void DrawLogin(void) {
    DrawRectangle(0, 0, 1280, 720, C_BG);
    
    Rectangle box = {490, 210, 300, 350};
    DrawRectangleRec(box, C_PANEL);
    DrawRectangleLinesEx(box, 2, C_ACCENT);
    
    DrawText("SYSTEM LOGIN", 560, 235, 20, C_ACCENT);
    
    // Array of input field pointers for unified handling
    char *fields[] = {g_user, g_pass};
    
    for (int i = 0; i < 2; i++) {
        const char *label = (i == 0) ? "Username:" : "Password:";
        DrawText(label, 510, 275 + i * 80, 14, GRAY);
        
        Rectangle r = {510, 295 + i * 80, 260, 40};
        DrawRectangleRec(r, BLACK);
        
        // Highlight focused field with accent color
        Color border = (g_login_focus == i) ? C_ACCENT : DARKGRAY;
        DrawRectangleLinesEx(r, 1, border);
        
        // Switch focus on click
        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(0)) {
            g_login_focus = i;
        }
        
        // Display password as asterisks; username as plain text
        if (i == 1) {
            char stars[MAX_PASS_LEN + 1] = {0};
            memset(stars, '*', strlen(g_pass));
            DrawText(stars, 520, 305 + i * 80, 18, WHITE);
        } else {
            DrawText(fields[i], 520, 305 + i * 80, 18, WHITE);
        }
    }
    
    // LOGIN BUTTON
    Rectangle btn = {510, 460, 260, 45};
    bool hovering = CheckCollisionPointRec(GetMousePosition(), btn);
    
    // Hover effect: full opacity when hovering, faded otherwise
    DrawRectangleRec(btn, hovering ? C_ACCENT : Fade(C_ACCENT, 0.3f));
    DrawText("LOGIN", 610, 472, 20, hovering ? BLACK : WHITE);
    
    // TEXT INPUT HANDLING
    int key = GetCharPressed();
    while (key > 0) {
        int len = strlen(fields[g_login_focus]);
        // Only add character if field not full (leave room for null terminator)
        if (len < MAX_PASS_LEN - 1) {
            fields[g_login_focus][len] = (char)key;
            fields[g_login_focus][len + 1] = '\0';
        }
        key = GetCharPressed();
    }
    
    // BACKSPACE HANDLING
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int len = strlen(fields[g_login_focus]);
        if (len > 0) {
            fields[g_login_focus][len - 1] = '\0';
        }
    }
    
    // TAB: Switch between username and password fields
    if (IsKeyPressed(KEY_TAB)) {
        g_login_focus = !g_login_focus;
    }
    
    // ENTER or BUTTON CLICK: Validate credentials
    if (IsKeyPressed(KEY_ENTER) || (hovering && IsMouseButtonPressed(0))) {
        if (!strcmp(g_user, "admin") && !strcmp(g_pass, "admin")) {
            g_role = 1;  // Admin role
            g_page = Page.DASH;
        } else if (!strcmp(g_user, "user") && !strcmp(g_pass, "user")) {
            g_role = 0;  // User role
            g_page = Page.DASH;
        } else {
            SetMsg("Invalid Credentials");
        }
    }
}

/**
 * DrawUI(): Renders permanent UI elements (sidebar + topbar)
 * Called on every frame when not on login screen
 * 
 * Sidebar Features:
 *  - Navigation menu (Dashboard, Parking Map, Vehicle List)
 *  - Logout button
 *  - Exit button
 *  - Current role display (ADMIN in red, USER in green)
 *
 * Topbar Features:
 *  - Role indicator
 *  - Message display area
 */
void DrawUI(void) {
    // SIDEBAR
    DrawRectangle(0, 0, SIDEBAR_W, 720, C_PANEL);
    
    const char *nav[] = {"DASHBOARD", "PARKING MAP", "VEHICLE LIST", "LOGOUT", "EXIT"};
    
    for (int i = 0; i < 5; i++) {
        Rectangle r = {10, 100 + i * 50, SIDEBAR_W - 20, 40};
        
        // Handle navigation clicks
        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(0)) {
            if (i < 3) {
                g_page = i;  // Switch to DASH, MAP, or LIST
            } else if (i == 3) {
                // LOGOUT: Clear credentials and return to login
                g_page = Page.LOGIN;
                memset(g_user, 0, MAX_PASS_LEN);
                memset(g_pass, 0, MAX_PASS_LEN);
            } else {
                // EXIT: Terminate program
                exit(0);
            }
        }
        
        // Highlight current page in accent color
        Color text_color = (g_page == i) ? C_ACCENT : WHITE;
        DrawText(nav[i], 30, 112 + i * 50, 14, text_color);
    }
    
    // TOPBAR
    DrawRectangle(SIDEBAR_W, 0, 1080, TOPBAR_H, C_PANEL);
    
    // Display role with color coding (Red for Admin, Green for User)
    const char *role_text = g_role ? "ADMIN" : "USER";
    Color role_color = g_role ? RED : GREEN;
    DrawText(role_text, SIDEBAR_W + 20, 22, 16, role_color);
    
    // Display temporary message if active
    if (g_msg_t > 0) {
        DrawText(g_msg, SIDEBAR_W + 20, 680, 16, C_ACCENT);
    }
}

/**
 * DrawDash(): Renders dashboard with parking statistics
 * Shows counts of slots by status and total revenue
 * 
 * Dashboard displays:
 *  - Available slots (green)
 *  - Occupied slots (orange)
 *  - Reserved slots (red)
 *  - My Vehicle slots (blue, for future use)
 *  - Total accumulated revenue
 */
void DrawDash(void) {
    // Count slots by status
    int counts[4] = {0};
    for (int i = 0; i < MAX_SLOTS; i++) {
        counts[g_slots[i].status]++;
    }
    
    const char *labels[] = {"Available", "Occupied", "Reserved", "My Vehicle"};
    
    // Draw 4 stat cards in 2x2 grid
    for (int i = 0; i < 4; i++) {
        Rectangle r = {
            SIDEBAR_W + 40 + (i % 2) * 450,
            100 + (i / 2) * 200,
            400, 150
        };
        
        DrawRectangleRec(r, C_PANEL);
        DrawRectangleLinesEx(r, 2, C_STAT[i]);
        
        // Label and count with status-specific color
        DrawText(labels[i], r.x + 20, r.y + 20, 20, GRAY);
        DrawText(TextFormat("%d", counts[i]), r.x + 20, r.y + 60, 50, C_STAT[i]);
    }
    
    // Revenue display at bottom
    DrawText(TextFormat("Total Revenue: Rs. %.2f", g_revenue),
             SIDEBAR_W + 40, 550, 24, WHITE);
}

/**
 * HandleMap(): Renders interactive parking map with slot interaction
 * 
 * Features:
 *  - Visual road/driveway (gray bar with white dashes)
 *  - All 21 parking slots with color-coded status
 *  - Hover effect on slots
 *  - Click interaction:
 *    - Users: Click available slot to open entry modal
 *    - Admins: Click occupied/reserved slot to process exit and calculate fare
 *
 * Fare Calculation: 1 Rupee per 10 seconds parked
 */
void HandleMap(void) {
    // Draw road/driveway
    DrawRectangle(SIDEBAR_W + 20, TOPBAR_H + 180, 1040, 90, Fade(GRAY, 0.3f));
    
    // Draw road markings (dashes)
    for (int i = 0; i < 10; i++) {
        DrawRectangle(SIDEBAR_W + 50 + i * 100, TOPBAR_H + 222, 40, 5, WHITE);
    }
    
    // Draw all parking slots
    for (int i = 0; i < MAX_SLOTS; i++) {
        bool hovering = CheckCollisionPointRec(GetMousePosition(), g_slots[i].rect);
        
        // Fade slot color based on hover state (0.4 = more visible, 0.2 = default)
        Color slot_color = Fade(C_STAT[g_slots[i].status], hovering ? 0.4f : 0.2f);
        DrawRectangleRec(g_slots[i].rect, slot_color);
        DrawRectangleLinesEx(g_slots[i].rect, 2, C_STAT[g_slots[i].status]);
        
        // Slot number (S1, S2, ..., S21)
        DrawText(TextFormat("S%d", i + 1),
                 g_slots[i].rect.x + 10, g_slots[i].rect.y + 10, 16, WHITE);
        
        // Display vehicle plate if slot is occupied/reserved
        if (g_slots[i].status != Status.AVAIL) {
            DrawText(g_slots[i].plate,
                     g_slots[i].rect.x + 5, g_slots[i].rect.y + 70, 10, C_ACCENT);
        }
        
        // CLICK HANDLING
        if (hovering && IsMouseButtonPressed(0)) {
            // USER: Click available slot to enter vehicle
            if (g_slots[i].status == Status.AVAIL && g_role == 0) {
                g_modal_idx = i;  // Open modal for this slot
                g_in_plate[0] = g_in_type[0] = '\0';  // Clear input fields
                g_modal_focus = 0;
            }
            // ADMIN: Click occupied/reserved slot to process exit
            else if (g_slots[i].status != Status.AVAIL && g_role == 1) {
                // Calculate fare: 1 Rupee per FARE_PER_SECONDS seconds
                long duration = time(NULL) - g_slots[i].entry_t;
                float fare = (float)duration / FARE_PER_SECONDS;
                
                g_revenue += fare;
                LogHistory(g_slots[i].plate, fare);
                
                g_slots[i].status = Status.AVAIL;  // Mark slot as available
                Save();
                
                SetMsg(TextFormat("S%d Released. Fare: Rs. %.2f", i + 1, fare));
            }
        }
    }
}

/**
 * DrawList(): Renders occupied vehicle list in tabular format
 * 
 * Columns:
 *  - Slot number
 *  - Vehicle plate
 *  - Vehicle type
 *  - Parking duration (in seconds)
 *  - Current status (OCC = Occupied, RES = Reserved)
 *
 * Displays only non-available slots (occupied or reserved vehicles)
 */
void DrawList(void) {
    // Table header
    DrawText("SLOT    PLATE        TYPE        DURATION    STATUS",
             SIDEBAR_W + 40, 100, 18, C_ACCENT);
    
    int y = 140;
    for (int i = 0; i < MAX_SLOTS; i++) {
        // Skip available slots (show only parked vehicles)
        if (g_slots[i].status == Status.AVAIL) {
            continue;
        }
        
        // Calculate parking duration in seconds
        long duration = time(NULL) - g_slots[i].entry_t;
        
        // Format and display row
        const char *status_str = (g_slots[i].status == Status.OCCUPIED) ? "OCC" : "RES";
        DrawText(TextFormat("S%d      %-12s %-10s %lds        %s",
                            i + 1, g_slots[i].plate, g_slots[i].type, duration, status_str),
                 SIDEBAR_W + 40, y, 16, WHITE);
        
        y += 30;  // Move to next row
    }
}

/* ==========================================
 * PARKING MODAL - Vehicle Entry Dialog
 * ========================================== */

/**
 * Modal Dialog for vehicle entry (rendered in main loop when g_modal_idx != -1)
 * 
 * Features:
 *  - Two input fields: Vehicle Plate and Vehicle Type
 *  - Field focus indication
 *  - Instructions for user
 *  - Input validation (plate number required)
 *  - Keyboard controls: TAB (switch field), ENTER (confirm), ESC (cancel)
 */
void DrawModal(void) {
    if (g_modal_idx == -1) {
        return;  // No modal to display
    }
    
    // Darkened background overlay (60% opacity)
    DrawRectangle(0, 0, 1280, 720, Fade(BLACK, 0.6f));
    
    Rectangle box = {440, 240, 400, 280};
    DrawRectangleRec(box, C_PANEL);
    DrawRectangleLinesEx(box, 2, C_ACCENT);
    
    DrawText(TextFormat("PARKING IN S%d", g_modal_idx + 1), 460, 260, 20, WHITE);
    
    // Input fields for plate and type
    char *m_fields[] = {g_in_plate, g_in_type};
    
    for (int i = 0; i < 2; i++) {
        const char *label = (i == 0) ? "Vehicle Number:" : "Vehicle Type:";
        DrawText(label, 460, 300 + i * 70, 14, GRAY);
        
        Rectangle r = {460, 320 + i * 70, 360, 40};
        DrawRectangleRec(r, BLACK);
        
        // Highlight focused field
        Color border = (g_modal_focus == i) ? C_ACCENT : DARKGRAY;
        DrawRectangleLinesEx(r, 1, border);
        
        // Switch focus on click
        if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(0)) {
            g_modal_focus = i;
        }
        
        DrawText(m_fields[i], 470, 330 + i * 70, 18, GREEN);
    }
    
    // TEXT INPUT HANDLING
    int k = GetCharPressed();
    while (k > 0) {
        int l = strlen(m_fields[g_modal_focus]);
        // Limit input to prevent buffer overflow
        if (l < (g_modal_focus == 0 ? MAX_PLATE_LEN - 1 : MAX_TYPE_LEN - 1)) {
            m_fields[g_modal_focus][l] = (char)k;
            m_fields[g_modal_focus][l + 1] = '\0';
        }
        k = GetCharPressed();
    }
    
    // BACKSPACE HANDLING
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int l = strlen(m_fields[g_modal_focus]);
        if (l > 0) {
            m_fields[g_modal_focus][l - 1] = '\0';
        }
    }
    
    // TAB: Switch between plate and type fields
    if (IsKeyPressed(KEY_TAB)) {
        g_modal_focus = !g_modal_focus;
    }
    
    // ENTER: Confirm parking (plate is required)
    if (IsKeyPressed(KEY_ENTER) && strlen(g_in_plate) > 0) {
        g_slots[g_modal_idx].status = Status.OCCUPIED;
        g_slots[g_modal_idx].entry_t = time(NULL);
        strcpy(g_slots[g_modal_idx].plate, g_in_plate);
        strcpy(g_slots[g_modal_idx].type, g_in_type);
        
        g_modal_idx = -1;  // Close modal
        Save();
        SetMsg("Parking Confirmed");
    }
    
    // ESC: Cancel modal without saving
    if (IsKeyPressed(KEY_ESCAPE)) {
        g_modal_idx = -1;
    }
    
    // Instructions
    DrawText("TAB to Switch | ENTER to Confirm | ESC to Cancel",
             460, 460, 11, GRAY);
}

/* ==========================================
 * MAIN FUNCTION - Application Entry Point
 * ========================================== */

/**
 * main(): Initializes Raylib window and main application loop
 * 
 * Initialization:
 *  - Creates 1280x720 window
 *  - Sets target FPS to 60
 *  - Loads saved parking state
 *
 * Main Loop:
 *  - Handles all user input and rendering
 *  - Updates message display timer
 *  - Renders appropriate page based on g_page state
 *  - Draws modal if slot modal is open
 *
 * Cleanup:
 *  - Writes final revenue report to file
 *  - Closes Raylib window
 *
 * @return: 0 on successful execution
 */
int main(void) {
    // Initialize Raylib window
    InitWindow(1280, 720, "Smart Parking System");
    SetTargetFPS(60);  // 60 frames per second
    
    // Load parking data from previous session
    InitData();
    
    // MAIN APPLICATION LOOP
    while (!WindowShouldClose()) {
        // Update message display timer (decrease by frame time each frame)
        if (g_msg_t > 0) {
            g_msg_t -= GetFrameTime();
        }
        
        // BEGIN FRAME RENDERING
        BeginDrawing();
        ClearBackground(C_BG);
        
        // PAGE ROUTING - Render different content based on current page
        if (g_page == Page.LOGIN) {
            DrawLogin();  // Show login screen (no sidebar/topbar)
        } else {
            DrawUI();     // Show sidebar and topbar on all other pages
            
            // Render page-specific content
            if (g_page == Page.DASH) {
                DrawDash();
            } else if (g_page == Page.MAP) {
                HandleMap();
            } else if (g_page == Page.LIST) {
                DrawList();
            }
        }
        
        // Draw modal overlay if a slot modal is open
        DrawModal();
        
        // END FRAME RENDERING
        EndDrawing();
    }
    
    // CLEANUP AND EXIT
    // Write final revenue report to file for record keeping
    FILE *report = fopen("final_report.txt", "w");
    if (report) {
        fprintf(report, "Total Revenue: Rs. %.2f\n", g_revenue);
        fclose(report);
    }
    
    CloseWindow();  // Close Raylib window and cleanup resources
    return 0;
}