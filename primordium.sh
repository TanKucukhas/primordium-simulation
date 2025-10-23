#!/bin/bash

# Primordium Management Script
# Usage: ./primordium.sh [start|stop|restart|status|build|clean]

PROJECT_DIR="/Users/tankucukhas/workspace/primordium"
BUILD_DIR="$PROJECT_DIR/build"
BINARY_NAME="primordium"
PID_FILE="$PROJECT_DIR/primordium.pid"
LOG_FILE="$PROJECT_DIR/primordium.log"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${BLUE}[PRIMORDIUM]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if process is running
is_running() {
    if [ -f "$PID_FILE" ]; then
        local pid=$(cat "$PID_FILE")
        if ps -p "$pid" > /dev/null 2>&1; then
            return 0
        else
            rm -f "$PID_FILE"
            return 1
        fi
    fi
    return 1
}

# Start Primordium
start() {
    print_status "Starting Primordium simulation..."
    
    if is_running; then
        print_warning "Primordium is already running (PID: $(cat $PID_FILE))"
        return 1
    fi
    
    # Check if binary exists
    if [ ! -f "$BUILD_DIR/$BINARY_NAME" ]; then
        print_error "Binary not found. Run './primordium.sh build' first."
        return 1
    fi
    
    # Start the simulation
    cd "$BUILD_DIR"
    nohup ./$BINARY_NAME > "$LOG_FILE" 2>&1 &
    local pid=$!
    echo $pid > "$PID_FILE"
    
    print_success "Primordium started with PID: $pid"
    print_status "Log file: $LOG_FILE"
    print_status "Use './primordium.sh status' to check status"
    print_status "Use './primordium.sh stop' to stop the simulation"
}

# Stop Primordium
stop() {
    print_status "Stopping Primordium simulation..."
    
    if ! is_running; then
        print_warning "Primordium is not running"
        return 1
    fi
    
    local pid=$(cat "$PID_FILE")
    kill -TERM "$pid" 2>/dev/null
    
    # Wait for graceful shutdown
    local count=0
    while ps -p "$pid" > /dev/null 2>&1 && [ $count -lt 10 ]; do
        sleep 1
        count=$((count + 1))
    done
    
    # Force kill if still running
    if ps -p "$pid" > /dev/null 2>&1; then
        print_warning "Force killing process..."
        kill -KILL "$pid" 2>/dev/null
    fi
    
    rm -f "$PID_FILE"
    print_success "Primordium stopped"
}

# Restart Primordium
restart() {
    print_status "Restarting Primordium simulation..."
    stop
    sleep 2
    start
}

# Show status
status() {
    print_status "Primordium Status:"
    echo "=================="
    
    if is_running; then
        local pid=$(cat "$PID_FILE")
        print_success "Running (PID: $pid)"
        
        # Show recent log entries
        if [ -f "$LOG_FILE" ]; then
            echo ""
            print_status "Recent log entries:"
            tail -n 5 "$LOG_FILE"
        fi
    else
        print_warning "Not running"
    fi
    
    echo ""
    print_status "Available commands:"
    echo "  start   - Start the simulation"
    echo "  stop    - Stop the simulation"
    echo "  restart - Restart the simulation"
    echo "  status  - Show current status"
    echo "  build   - Build the project"
    echo "  clean   - Clean build files"
    echo "  logs    - Show live log output"
}

# Build the project
build() {
    print_status "Building Primordium..."
    
    if [ ! -d "$BUILD_DIR" ]; then
        print_status "Creating build directory..."
        mkdir -p "$BUILD_DIR"
    fi
    
    cd "$BUILD_DIR"
    
    # Run CMake if needed
    if [ ! -f "Makefile" ]; then
        print_status "Running CMake..."
        cmake .. || {
            print_error "CMake failed"
            return 1
        }
    fi
    
    # Build the project
    print_status "Compiling..."
    make -j$(nproc 2>/dev/null || echo 4) || {
        print_error "Build failed"
        return 1
    }
    
    # Copy data files
    if [ ! -d "data" ]; then
        mkdir -p data
        cp ../data/rules.prm data/ 2>/dev/null || true
    fi
    
    print_success "Build completed successfully"
}

# Clean build files
clean() {
    print_status "Cleaning build files..."
    
    if [ -d "$BUILD_DIR" ]; then
        rm -rf "$BUILD_DIR"
        print_success "Build directory cleaned"
    else
        print_warning "No build directory found"
    fi
    
    # Clean log and pid files
    rm -f "$LOG_FILE" "$PID_FILE"
    print_success "Log and PID files cleaned"
}

# Show live logs
logs() {
    if [ -f "$LOG_FILE" ]; then
        print_status "Showing live log output (Ctrl+C to exit):"
        tail -f "$LOG_FILE"
    else
        print_warning "No log file found"
    fi
}

# Main script logic
case "${1:-status}" in
    start)
        start
        ;;
    stop)
        stop
        ;;
    restart)
        restart
        ;;
    status)
        status
        ;;
    build)
        build
        ;;
    clean)
        clean
        ;;
    logs)
        logs
        ;;
    *)
        echo "Usage: $0 {start|stop|restart|status|build|clean|logs}"
        echo ""
        echo "Commands:"
        echo "  start   - Start the Primordium simulation"
        echo "  stop    - Stop the running simulation"
        echo "  restart - Restart the simulation"
        echo "  status  - Show current status and recent logs"
        echo "  build   - Build the project from source"
        echo "  clean   - Clean all build files and logs"
        echo "  logs    - Show live log output"
        exit 1
        ;;
esac
