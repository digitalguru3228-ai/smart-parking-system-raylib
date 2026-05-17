# Smart Parking System

A modern, interactive parking lot management system built with C and Raylib, featuring user authentication, real-time parking status tracking, and automated revenue calculation.

## 📋 Overview

Smart Parking System is a desktop application designed to manage parking slots efficiently. It supports multiple user roles (Admin and User), provides real-time parking visualization, and maintains detailed records of vehicle entries, exits, and revenue generated.

### Key Features

✅ **User Authentication**
- Two-tier login system: Admin and User roles
- Secure credential validation
- Session-based access control

✅ **Parking Management**
- 21 parking slots with visual grid layout
- Real-time status monitoring (Available, Occupied, Reserved)
- Interactive parking map with hover effects
- Slot-specific vehicle tracking

✅ **Revenue System**
- Automated fare calculation: 1 Rupee per 10 seconds
- Real-time revenue tracking and dashboard display
- Historical logging of all transactions
- Final session report generation

✅ **User Interfaces**
- **Dashboard**: Statistics overview with slot counts by status
- **Parking Map**: Interactive visual representation of all slots
- **Vehicle List**: Tabular view of currently parked vehicles with duration
- **Login Screen**: Secure authentication interface

✅ **Data Persistence**
- Binary file storage (`parking.dat`) for fast data access
- Text-based transaction logs (`history.txt`) for auditing
- Automatic save on every operation
- Session recovery on application restart

## 🎮 Default Credentials

For testing purposes, use these login credentials:
