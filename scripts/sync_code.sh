#!/bin/bash

# STM32 + Cursor 代碼同步腳本
# 用途: 將 Cursor 開發的代碼同步到 STM32CubeIDE 項目中

# 顏色定義
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 項目路徑
WORKSPACE_DIR="$HOME/STM32Workspace/SmartShower"
CURSOR_SRC="$WORKSPACE_DIR/Cursor_Development/src"
CURSOR_DOCS="$WORKSPACE_DIR/Cursor_Development/docs"
STM32_PROJECT="$WORKSPACE_DIR/STM32_Project"
SHARED_DIR="$WORKSPACE_DIR/Shared"

# 檢查目錄存在性
check_directories() {
    echo -e "${BLUE}檢查目錄結構...${NC}"
    
    if [ ! -d "$CURSOR_SRC" ]; then
        echo -e "${RED}錯誤: Cursor 開發目錄不存在${NC}"
        exit 1
    fi
    
    if [ ! -d "$SHARED_DIR" ]; then
        echo -e "${YELLOW}創建共享目錄...${NC}"
        mkdir -p "$SHARED_DIR"
    fi
    
    echo -e "${GREEN}✓ 目錄檢查完成${NC}"
}

# 同步 C 源文件
sync_source_files() {
    echo -e "${BLUE}同步源文件 (.c)...${NC}"
    
    if [ -d "$CURSOR_SRC" ] && [ "$(ls -A $CURSOR_SRC/*.c 2>/dev/null)" ]; then
        cp "$CURSOR_SRC"/*.c "$SHARED_DIR"/
        echo -e "${GREEN}✓ C 源文件已同步${NC}"
        
        # 如果 STM32 項目存在，也同步過去
        if [ -d "$STM32_PROJECT/Core/Src" ]; then
            cp "$CURSOR_SRC"/*.c "$STM32_PROJECT/Core/Src"/
            echo -e "${GREEN}✓ 已同步到 STM32 項目 Src 目錄${NC}"
        fi
    else
        echo -e "${YELLOW}! 無 C 源文件需要同步${NC}"
    fi
}

# 同步頭文件
sync_header_files() {
    echo -e "${BLUE}同步頭文件 (.h)...${NC}"
    
    if [ -d "$CURSOR_SRC" ] && [ "$(ls -A $CURSOR_SRC/*.h 2>/dev/null)" ]; then
        cp "$CURSOR_SRC"/*.h "$SHARED_DIR"/
        echo -e "${GREEN}✓ 頭文件已同步${NC}"
        
        # 如果 STM32 項目存在，也同步過去
        if [ -d "$STM32_PROJECT/Core/Inc" ]; then
            cp "$CURSOR_SRC"/*.h "$STM32_PROJECT/Core/Inc"/
            echo -e "${GREEN}✓ 已同步到 STM32 項目 Inc 目錄${NC}"
        fi
    else
        echo -e "${YELLOW}! 無頭文件需要同步${NC}"
    fi
}

# 反向同步 (從 STM32 項目回 Cursor)
reverse_sync() {
    if [ "$1" = "--reverse" ]; then
        echo -e "${BLUE}反向同步: STM32 → Cursor...${NC}"
        
        if [ -d "$STM32_PROJECT/Core/Src" ]; then
            cp "$STM32_PROJECT/Core/Src"/*.c "$CURSOR_SRC"/ 2>/dev/null
            echo -e "${GREEN}✓ C 文件已從 STM32 同步到 Cursor${NC}"
        fi
        
        if [ -d "$STM32_PROJECT/Core/Inc" ]; then
            cp "$STM32_PROJECT/Core/Inc"/*.h "$CURSOR_SRC"/ 2>/dev/null
            echo -e "${GREEN}✓ 頭文件已從 STM32 同步到 Cursor${NC}"
        fi
    fi
}

# 顯示統計信息
show_statistics() {
    echo -e "${BLUE}同步統計:${NC}"
    
    C_FILES=$(find "$SHARED_DIR" -name "*.c" 2>/dev/null | wc -l)
    H_FILES=$(find "$SHARED_DIR" -name "*.h" 2>/dev/null | wc -l)
    
    echo -e "  C 源文件: ${GREEN}$C_FILES${NC} 個"
    echo -e "  頭文件: ${GREEN}$H_FILES${NC} 個"
    echo -e "  同步時間: ${GREEN}$(date '+%Y-%m-%d %H:%M:%S')${NC}"
}

# 備份功能
backup_code() {
    if [ "$1" = "--backup" ]; then
        BACKUP_DIR="$WORKSPACE_DIR/backup/$(date '+%Y%m%d_%H%M%S')"
        mkdir -p "$BACKUP_DIR"
        
        echo -e "${BLUE}創建代碼備份...${NC}"
        cp -r "$CURSOR_SRC" "$BACKUP_DIR/cursor_src" 2>/dev/null
        cp -r "$SHARED_DIR" "$BACKUP_DIR/shared" 2>/dev/null
        
        if [ -d "$STM32_PROJECT/Core" ]; then
            cp -r "$STM32_PROJECT/Core" "$BACKUP_DIR/stm32_core" 2>/dev/null
        fi
        
        echo -e "${GREEN}✓ 備份已創建: $BACKUP_DIR${NC}"
    fi
}

# Git 提交功能
git_commit() {
    if [ "$1" = "--git" ]; then
        echo -e "${BLUE}提交代碼到 Git...${NC}"
        cd "$WORKSPACE_DIR"
        
        if [ -d ".git" ]; then
            git add .
            git commit -m "自動同步: $(date '+%Y-%m-%d %H:%M:%S')"
            echo -e "${GREEN}✓ Git 提交完成${NC}"
        else
            echo -e "${YELLOW}! 未找到 Git 倉庫，跳過提交${NC}"
        fi
    fi
}

# 顯示幫助信息
show_help() {
    echo -e "${BLUE}STM32 + Cursor 代碼同步工具${NC}"
    echo ""
    echo -e "${GREEN}用法:${NC}"
    echo "  ./sync_code.sh            # 標準同步 (Cursor → STM32)"
    echo "  ./sync_code.sh --reverse  # 反向同步 (STM32 → Cursor)"
    echo "  ./sync_code.sh --backup   # 創建備份後同步"
    echo "  ./sync_code.sh --git      # 同步後自動 Git 提交"
    echo "  ./sync_code.sh --help     # 顯示此幫助"
    echo ""
    echo -e "${GREEN}組合使用:${NC}"
    echo "  ./sync_code.sh --backup --git  # 備份 + 同步 + Git 提交"
}

# 主函數
main() {
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  STM32 + Cursor 代碼同步工具 v1.0    ${NC}"
    echo -e "${GREEN}========================================${NC}"
    
    # 檢查參數
    if [ "$1" = "--help" ]; then
        show_help
        exit 0
    fi
    
    # 創建必要的目錄
    mkdir -p "$CURSOR_SRC"
    mkdir -p "$CURSOR_DOCS"
    
    # 執行檢查
    check_directories
    
    # 執行備份 (如果需要)
    backup_code "$@"
    
    # 執行同步
    if [ "$1" = "--reverse" ] || [ "$2" = "--reverse" ]; then
        reverse_sync --reverse
    else
        sync_source_files
        sync_header_files
    fi
    
    # 顯示統計
    show_statistics
    
    # Git 提交 (如果需要)
    git_commit "$@"
    
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}          同步完成！                     ${NC}"
    echo -e "${GREEN}========================================${NC}"
}

# 運行主函數
main "$@"