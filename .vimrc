call plug#begin('~/.vim/plugged')
Plug 'preservim/nerdtree'
Plug 'ryanoasis/vim-devicons'
Plug 'vim-airline/vim-airline'
Plug 'vim-airline/vim-airline-themes'
Plug 'junegunn/fzf', { 'do': { -> fzf#install() } }
Plug 'junegunn/fzf.vim'
Plug 'neoclide/coc.nvim', {'branch': 'release'}
Plug 'tpope/vim-fugitive'
Plug 'airblade/vim-gitgutter'
Plug 'bfrg/vim-cpp-modern'
Plug 'puremourning/vimspector'
Plug 'majutsushi/tagbar'
Plug 'jiangmiao/auto-pairs'
Plug 'tpope/vim-surround'
call plug#end()


set nocompatible
syntax enable
filetype plugin indent on
set encoding=utf-8
set fileencoding=utf-8
set hidden
set updatetime=100
set timeoutlen=300
set clipboard=unnamedplus
set mouse=a
set number relativenumber
set signcolumn=yes
set cursorline
set colorcolumn=80
set scrolloff=15
set sidescrolloff=15
set wrap linebreak
set tabstop=4
set shiftwidth=4
set softtabstop=4
set expandtab
set smartindent
set cindent
set foldmethod=syntax
set foldlevel=99
set noswapfile
set nobackup
set nowritebackup
set undodir=~/.vim/undodir
set undofile
set ignorecase
set smartcase
set incsearch
set hlsearch
set path+=/usr/include/**,/usr/local/include/**,/usr/src/**,./include/**,./src/**,./lib/**
set wildmenu
set wildmode=longest:full,full
set termguicolors
set background=dark


hi Normal guibg=#1e1e2e guifg=#cdd6f4 ctermbg=234 ctermfg=252
hi CursorLine guibg=#313244 ctermbg=235 cterm=NONE
hi LineNr guifg=#6c7086 guibg=#1e1e2e ctermfg=242
hi CursorLineNr guifg=#f38ba8 guibg=#313244 gui=bold ctermfg=204 cterm=bold
hi ColorColumn guibg=#313244 ctermbg=235
hi MatchParen guifg=#f9e2af guibg=#45475a gui=bold ctermfg=220 cterm=bold


hi Identifier guifg=#89b4fa gui=NONE ctermfg=111
hi String guifg=#a6e3a1 ctermfg=150
hi Comment guifg=#6c7086 gui=italic ctermfg=242

augroup C_Advanced_Syntax
    autocmd!
    autocmd FileType c,cpp syntax match cCustomTypes "\<\h\w*_t\>"
    autocmd FileType c,cpp syntax keyword cCoreTypes struct union enum typedef size_t ssize_t pid_t uint32_t uint64_t int32_t int8_t uint8_t
    autocmd FileType c,cpp syntax keyword cMemory malloc calloc realloc free mmap munmap memset memcpy memmove bzero
    autocmd FileType c,cpp syntax keyword cSockets socket bind listen accept connect send recv sendto recvfrom getsockopt setsockopt inet_pton inet_ntoa htonl htons ntohl ntohs select poll epoll_wait epoll_ctl epoll_create
    autocmd FileType c,cpp syntax keyword cSyscalls fork execve execvp wait waitpid exit kill signal sigaction pipe dup dup2 read write open close fcntl ioctl
    autocmd FileType c,cpp syntax match cUserFunc "\<\h\w*\>\(\s*(\)\@="
    autocmd FileType c,cpp syntax match cPointer "\*"
augroup END

hi cCustomTypes guifg=#cba6f7 gui=bold
hi cCoreTypes guifg=#f38ba8 gui=bold
hi cMemory guifg=#f9e2af gui=bold
hi cSockets guifg=#eba0ac gui=bold
hi cSyscalls guifg=#fab387 gui=bold
hi cUserFunc guifg=#89dceb gui=bold
hi cPointer guifg=#f5c2e7 gui=bold


let mapleader = " "
nnoremap <leader>h :nohlsearch<CR>
nnoremap <C-h> <C-w>h
nnoremap <C-j> <C-w>j
nnoremap <C-k> <C-w>k
nnoremap <C-l> <C-w>l
nnoremap <leader>n :NERDTreeFocus<CR>
nnoremap <C-n> :NERDTreeToggle<CR>
nnoremap <F8> :TagbarToggle<CR>
nnoremap <C-p> :Files<CR>
nnoremap <leader>f :Rg<CR>
nnoremap <leader>b :Buffers<CR>
nnoremap <F5> :w<CR>:!gcc -Wall -Wextra -Werror -O3 -I./include -L./lib % -o %< && ./%<<CR>
nnoremap <F6> :w<CR>:!make<CR>
nnoremap <F7> :!make clean<CR>
nnoremap <F9> :w<CR>:!make run<CR>
set exrc
set secure

let g:coc_global_extensions = ['coc-clangd', 'coc-snippets', 'coc-json']

inoremap <silent><expr> <TAB> coc#pum#visible() ? coc#pum#next(1) : CheckBackspace() ? "\<Tab>" : coc#refresh()
inoremap <expr><S-TAB> coc#pum#visible() ? coc#pum#prev(1) : "\<C-h>"
inoremap <silent><expr> <CR> coc#pum#visible() ? coc#pum#confirm() : "\<CR>"

function! CheckBackspace() abort
  let col = col('.') - 1
  return !col || getline('.')[col - 1]  =~# '\s'
endfunction

nmap <silent> gd <Plug>(coc-definition)
nmap <silent> gy <Plug>(coc-type-definition)
nmap <silent> gi <Plug>(coc-implementation)
nmap <silent> gr <Plug>(coc-references)
nnoremap <leader>rn <Plug>(coc-rename)
nnoremap <leader>a  <Plug>(coc-codeaction-selected)
