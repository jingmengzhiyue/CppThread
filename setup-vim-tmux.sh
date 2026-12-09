#!/bin/sh
set -eu

: "${HOME:?HOME must point to the target user home directory}"

cat > "$HOME/.vimrc" <<'VIMRC'
" ==================== 基础配置 ====================

set nocompatible
set encoding=utf-8
set number
set cursorline
set mouse=a
set hidden
set autoindent
set smartindent
set tabstop=4
set shiftwidth=4
set expandtab
set nowrap
set incsearch
set hlsearch
set ignorecase
set smartcase
set wildmenu
set scrolloff=5
set laststatus=2

syntax enable
filetype plugin indent on

" ==================== 文件树配置 ====================

" 树形目录结构
let g:netrw_liststyle = 3

" 隐藏顶部帮助信息
let g:netrw_banner = 0

" 文件树最大宽度
let g:netrw_max_width = 135

" 文件树宽度占整个Vim窗口的百分比
let g:netrw_width_ratio = 25

" 在右侧已有窗口中打开文件
let g:netrw_browse_split = 4
let g:netrw_altv = 1
let g:netrw_chgwin = 2

" 保持当前工作目录
let g:netrw_keepdir = 1

" ==================== 文件树宽度自适应 ====================

" 根据当前Vim窗口宽度计算文件树宽度
function! NetrwAdaptiveWidth()
    return max([1, min([
        \ g:netrw_max_width,
        \ &columns * g:netrw_width_ratio / 100
        \ ])])
endfunction

" 初始化文件树宽度
let g:netrw_winsize = -NetrwAdaptiveWidth()

" 自动调整已打开的文件树
function! ResizeNetrw()
    let l:width = NetrwAdaptiveWidth()
    let g:netrw_winsize = -l:width

    if winnr('$') <= 1
        return
    endif

    for l:win in getwininfo()
        if l:win.tabnr == tabpagenr()
            \ && getbufvar(l:win.bufnr, '&filetype') ==# 'netrw'
            call win_execute(l:win.winid,
                \ 'vertical resize ' . l:width)
        endif
    endfor
endfunction

" ==================== 自动打开文件树 ====================

function! OpenProjectTree()
    if argc() == 1 && isdirectory(argv(0))
        let l:root = fnamemodify(argv(0), ':p')

        enew

        " 自动打开当前目录下第一个代码文件
        for l:name in sort(readdir(l:root))
            let l:path = l:root . '/' . l:name
            if filereadable(l:path) && l:name =~? '\.\(c\|cpp\|cc\|cxx\|h\|hpp\|py\|go\|rs\|java\|js\|ts\|sh\|lua\|vue\)$'
                execute 'edit ' . fnameescape(l:path)
                break
            endif
        endfor

        let g:netrw_winsize = -NetrwAdaptiveWidth()
        execute 'Lexplore ' . fnameescape(l:root)
        call ResizeNetrw()
    endif
endfunction

augroup ProjectTree
    autocmd!
    autocmd VimEnter * ++nested call OpenProjectTree()
    autocmd FileType netrw setlocal nonumber norelativenumber
    autocmd VimResized * call ResizeNetrw()
augroup END

" ==================== 快捷键 ====================

" F2 打开/关闭文件树
nnoremap <F2> :Lexplore<CR>

" 快速切换左右窗口
nnoremap <C-h> <C-w>h
nnoremap <C-l> <C-w>l

" 快速切换上下窗口
nnoremap <C-j> <C-w>j
nnoremap <C-k> <C-w>k

" F3 关闭搜索高亮
nnoremap <F3> :nohlsearch<CR>

" Ctrl+s 保存文件
nnoremap <C-s> :w<CR>
inoremap <C-s> <Esc>:w<CR>
VIMRC

printf '%s\n' 'set -g mouse on' > "$HOME/.tmux.conf"
