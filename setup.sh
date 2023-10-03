#!/bin/bash

SUDO="sudo"

function check_permission()
{
	if [ ${UID} -eq 0 ];then
		SUDO=
	fi
}

# check if returns not be expect value, will exit script
# ${1}=caller line
# ${2}=return value
# ${3}=expect value
function check_retnot_exit()
{
	# target caller line
	callerline=${1}

	# return integer value
	rv=${2}

	# expect integer value (0,1,...,etc)
	ev=${3}

	if [ ${rv} -ne ${ev} ];then
		echo "err:line:${callerline} failed"
		exit 1
	fi
}

function check_network()
{
	host www.bing.com 1>/dev/null 2>/dev/null
	ret=$?
	return ${ret}
}

function install_vim()
{
	${SUDO} apt-get install -y vim vim-gtk3
}

function install_bundle()
{
	git clone https://github.com/VundleVim/Vundle.vim ~/.vim/bundle/Vundle.vim
}

function install_config_bundle()
{
	cat /dev/null > ~/.vimrc
	cat >~/.vimrc<<EOF
">>>>>> this is configure for bundle
set nocompatible              " be iMproved, required
filetype off                 	     " required

set nocompatible              " be iMproved, required
filetype plugin on

" set the runtime path to include Vundle and initialize
set rtp+=~/.vim/bundle/Vundle.vim
call vundle#begin()

" let Vundle manage Vundle, required
Plugin 'VundleVim/Vundle.vim'

" All of your Plugins must be added before the following line
call vundle#end()            " required
filetype plugin indent on    " required
" To ignore plugin indent changes, instead use:
"filetype plugin on
"
" Brief help
" :PluginList       - lists configured plugins
" :PluginInstall    - installs plugins; append \`!\` to update or just :PluginUpdate
" :PluginSearch foo - searches for foo; append \`!\` to refresh local cache
" :PluginClean      - confirms removal of unused plugins; append \`!\` to auto-approve removal
"
" see :h vundle for more details or wiki for FAQ
" Put your non-Plugin stuff after this line
EOF
}

function install_ctags()
{
	${SUDO} apt-get install -y ctags cscope
}

function install_plugin_github()
{
	dir_cur=`pwd`
	cd ~/.vim/bundle

	#git clone https://github.com/vim-scripts/cscope_dynamic
	#set rtp+=${HOME}/.vim/bundle/cscope_dynamic

	#git clone https://github.com/vim-scripts/autoload_cscope.vim
	#set rtp+=${HOME}/.vim/bundle/autoload_cscope.vim

	cd ${dir_cur}
}

function install_plugin_bundles()
{

	cat >> ~/.vimrc << EOF

">>>>>> this is configure for bundle install list
Bundle 'taglist.vim'
Bundle "scrooloose/nerdtree" 
Bundle "wesleyche/SrcExpl" 
Bundle "majutsushi/tagbar"
Bundle "luochen1990/rainbow"
EOF
}

function install_plugin_runtimepath()
{
	cat >> ~/.vimrc << EOF
set rtp+=${HOME}/.vim/bundle/comments.vim
set rtp+=${HOME}/.vim/bundle/mark.vim
set rtp+=${HOME}/.vim/bundle/lookupfile
set rtp+=${HOME}/.vim/bundle/genutils
set rtp+=${HOME}/.vim/bundle/minibufexpl

set rtp+=${HOME}/.vim/bundle/taglist.vim
set rtp+=${HOME}/.vim/bundle/nerdtree
set rtp+=${HOME}/.vim/bundle/SrcExpl
set rtp+=${HOME}/.vim/bundle/tagbar
set rtp+=${HOME}/.vim/bundle/rainbow
set rtp+=${HOME}/.vim/bundle/indentLine
set rtp+=${HOME}/.vim/bundle/code_complete

EOF
}

function install_common_vimrc()
{
	cat >> ~/.vimrc << EOF

">>>>>> vimrc common settings
"   界面配置
set ttyfast
set completeopt=longest,menu    "让Vim的补全菜单行为与一般IDE一致
set statusline=\ %%F%m%r%h[%{(&fenc==\"\")?&enc:&fenc}%{(&bomb?\",BOM\":\"\")}]\ %w\ \ CWD:\ %r%{getcwd()}%h\ \ \ [POS(%P):%l/%L,%c]
set laststatus=1    "命令行高度,默认1
set number          "显示行号&nonumber
set ruler           "显示当前位置坐标
set hlsearch        "搜索高亮&nohlsearch
set ignorecase      "搜索模式里忽略大小写
set smartcase       "如果搜索模式包含大写字符
set incsearch       "开启搜索实时匹配功能&noincsearch
set wrap            "限制（长行显示关闭; nowrap-->打开）
set mousehide   "Hide the mouse cursor while typing
set t_ti= t_te= "设置退出vim时保留当前画面(防误删)
set mouse=a        "mouse=a启用鼠标;mouse-=a 关闭鼠标
set scrolloff=0     " 在上下移动光标时，光标的上方或下方至少会保留显示的行数
set showmatch       " 括号配对情况, 跳转并高亮一下匹配的括号
set showcmd         " 在状态栏显示正在输入的命令
set showmode        " 左下角显示当前vim模式
""set cursorcolumn    " 突出显示当前列
""set cursorline      " 突出显示当前行
set autoindent
set smartindent
set tabstop=4
set shiftwidth=4
"   对齐配置
filetype plugin indent on       "启动自动对齐
filetype indent on              "针对不同的文件类型采用不同的缩进格式
set autoindent  "自动缩进
set smartindent "智能缩进
set tabstop=4       " 设置Tab键的宽度        [等同的空格个数]
set shiftwidth=4    " 每一次缩进对应的空格数
set softtabstop=4  " 按退格键时可以一次删掉 4 个空格
set smarttab
"set expandtab       " 将Tab自动转化成空格,需要输入Tab时，使用Ctrl+V + Tab
set shiftround      " 缩进时，取整


"theme主题
"set background=dark
"set t_co=256
"设置标记一列的背景颜色和数字一行颜色一致
"hi! link signcolumn   linenr
"hi! link showmarkshll diffadd
"hi! link showmarkshlu diffchange
"for error highlight，防止错误整行标红导致看不清
"highlight clear spellbad
"highlight spellbad term=standout ctermfg=1 term=underline cterm=underline
"highlight clear spellcap
"highlight spellcap term=underline cterm=underline
"highlight clear spellrare
"highlight spellrare term=underline cterm=underline
"highlight clear SpellLocal
"highlight SpellLocal term=underline cterm=underline

"   文件配置
filetype on                     "检测文件类型
syntax enable                   "syntax switch enable
syntax on                       "syntax switch on
set wildignore=*.o,*~,*.pyc,*.class,*.swp,*.bak     "Ignore compiled files
set nocp    "vi compatible mode 该功能每次修改保存文件时自动插入头文件
set nobackup        "关闭自动备份
set autoread        "文件修改之后自动载入
set noswapfile      "关闭交换文件
set wildmenu        "增强模式中的命令行自动完成操作
set noautochdir     "自动改变当前目录位置autochdir
set encoding=utf-8  " 设置新文件的编码为 UTF-8
" 注：使用utf-8格式后，软件与程序源码、文件路径不能有中文，否则报错
set fileencodings=ucs-bom,utf-8,gbk,cp936,gb18030,big5
set fileencodings+=euc-jp,euc-kr,latin1,latin-1 " 设置支持打开的文件的编码
set termencoding=utf-8  " 下面这句只影响普通模式 (非图形界面) 下的 Vim
set formatoptions+=m    " 如遇Unicode值大于255的文本，不必等到空格再折行
set formatoptions+=B    " 合并两行中文时，不在中间加空格
set fileencoding=utf-8  "设置当前文件编码，可以更改
set ffs=unix,dos,mac    " 文件格式，默认 ffs=dos,unix
set fileformat=unix "设置新文件的<EOL>格式，dos（windows系统常用）
set fileformats=unix,dos,mac    "给出文件的<EOL>格式类型
"set backup
"set backupext=.bak
"set backupdir=/tmp/vimbk/


"插入模式下方向键的使用
imap <c-k> <Up>
imap <c-j> <Down>
imap <c-h> <Left>
imap <c-l> <Right>
"
"成对符号自动匹配
:inoremap " ""<ESC>i
:inoremap ' ''<ESC>i
:inoremap [ []<ESC>i
:inoremap < <><ESC>i
"
"
"关闭方向键方向功能:使用hjkl
"map <Left> <Nop>
"map <Right> <Nop>
"map <Up> <Nop>
"map <Down> <Nop>

" 删除多余空行
:nmap cl :1,$g/^$/d
" 删除行尾空格和tab符号
:nmap cs :1,$s/\s\+$//g
:nmap ct :1,$s/\t\+$//g
" 删除行尾^M符号
:nmap cm :1,$s/\r//g


EOF
}

function install_config_taglist()
{
	cat >> ~/.vimrc << EOF


">>>>>> taglist setting
filetype on
nmap <F7> :TlistToggle<CR>        "F7 Key = Tag list Toggling
let Tlist_Ctags_Cmd = "/usr/bin/ctags"    " whereis ctags
let Tlist_Inc_WinWidth = 0        "window width change off"
let Tlist_Exit_OnlyWindow = 0        
let Tlist_Auto_Open = 0            "VIM打开时
let Tlist_Use_Right_Window = 1


"autocmd 事件参数 匹配模式 :需要执行的命令、函数或脚本
"下列意思是，在启动vim时，自动执行指定命令"
"autocmd VimEnter * :cscope add cscope.out
"autocmd VimEnter * :set tags=tags
"autocmd VimEnter * :set tags+=${HOME}/.vim/systags
"autocmd VimEnter * :let g:LookupFile_TagExpr = '"filenametags"'

"退出vim编辑器时,根据是否创建工程来决定是否保存会话文件
function! DirectoryExists(directory)
    let l:directory = fnamemodify(a:directory, ':p')
    return isdirectory(l:directory) == 1
endfunction

"set sessionoptions=buffers,curdir,resize,folds,tabpages
let vim_workdir = 'vim_project'
"如果存在此目录,才保存相关的会话文件
if DirectoryExists(vim_workdir)
	autocmd VimLeave * :mks! vim_project/vim_session.vim
endif


"nmap <C-P>s :cs find s <C-R>=expand("<cword>")<CR><CR>
"nmap <C-P>g :cs find g <C-R>=expand("<cword>")<CR><CR>
"nmap <C-P>c :cs find c <C-R>=expand("<cword>")<CR><CR>
"nmap <C-P>t :cs find t <C-R>=expand("<cword>")<CR><CR>
"nmap <C-P>e :cs find e <C-R>=expand("<cword>")<CR><CR>
"nmap <C-P>f :cs find f <C-R>=expand("<cfile>")<CR><CR>
"nmap <C-P>i :cs find i ^<C-R>=expand("<cfile>")<CR>$<CR>
"nmap <C-P>d :cs find d <C-R>=expand("<cword>")<CR><CR>

EOF
}

function install_config_sourceexplorer()
{
	cat >> ~/.vimrc << EOF

">>>>>> Source Explorer Setting
nmap <F4> :SrcExplToggle<CR>
 "control+h进入左边的窗口
nmap <C-H> <C-W>h
 "control+j进入下边的窗口
nmap <C-J> <C-W>j
"control+k进入上边的窗口
nmap <C-K> <C-W>k
"control+l进入右边的窗口
nmap <C-L> <C-W>l
let g:Srcexpl_winHeight = 8
" // Set 100 ms for refreshing the Source Explorer
let g:SrcExpl_refreshTime = 600
" // Set "Enter" key to jump into the exact definition context
""let g:SrcExpl_jumpKey = "<ENTER>"
" // Set "Space" key for back  the definition context
""let g:SrcExpl_gobackKey = "<SPACE>"
nmap <C-I> <C-W>j:call g:SrcExpl_Jump()<CR>
nmap <C-B> :call g:SrcExpl_GoBack()<CR>
let g:SrcExpl_isUpdateTags = 0
EOF
}

function install_config_nerdtree()
{
	cat >> ~/.vimrc << EOF

">>>>>> NERD Tree Setting
let NERDTreeWinPos="left"
nnoremap <F2> :NERDTreeToggle<CR>
EOF
}

function install_config_lookupfile()
{
	cat >> ~/.vimrc << EOF

">>>>>> LookupFile Setting
"let g:LookupFile_TagExpr = './filenametags'
let g:LookupFile_MinPatLength = 2               "最少输入2个字符才开始查找
let g:LookupFile_PreserveLastPattern = 0        "不保存上次查找的字符串
let g:LookupFile_PreservePatternHistory = 1     "保存查找历史
let g:LookupFile_AlwaysAcceptFirst = 1          "回车打开第一个匹配项目
let g:LookupFile_AllowNewFiles = 0              "不允许创建不存在的文件
let g:LookupFile_RecentFileListSize = 30
let g:LookupFile_FileFilter = '\.class$\|\.o$\|\.obj$\|\.exe$\|\.jar$\|\.zip$\|\.war$\|\.ear$'
EOF
}

function install_config_rainbow()
{
	cat >> ~/.vimrc << EOF

let g:rainbow_active = 1 "via :RainbowToggle

EOF
}

function install_plugin_rainbow()
{
	echo ""
}

function install_config_indentline()
{
	cat >> ~/.vimrc << EOF

" 地址: https://github.com/Yggdroot/indentLine
let g:indentLine_enabled = 1
let g:indentLine_char = '|'
let g:indentLine_color_term = 239

EOF
}

function install_config_minibufexpl()
{
	cat >> ~/.vimrc << EOF

" 功能: 文件名缓冲区窗口插件
" 地址: https://github.com/fholgado/minibufexpl.vim
" 用法: 如下
" b 3   跳转到3号标签文件
" bd 3  删除3号标签文件名缓冲区
" bd 1 2 3  删除1,2,3号标签文件名缓冲区
" bfirst    跳转到第一个文件名缓冲区
" blast     跳转到最后一个文件名缓冲区
" bprevious 跳转到上一个文件名缓冲区
" bnext     跳转到下一个文件名缓冲区

EOF
}

function install_config_mark()
{
	cat >> ~/.vimrc << EOF

" 功能: 代码高亮标签标注
" 地址: https://github.com/Tuxdude/mark.vim
" 用法: 命令模式下光标选中或停留在某个单词或词块上, 输入【,m】即可标注，相同词块再输入【,m】即可取消标注
let g:mapleader = ","

EOF
}

function install_config_comments()
{
	cat >> ~/.vimrc << EOF

" 功能: 代码批量注释插件
" 地址: https://github.com/sudar/comments.vim
" 用法: <Ctrl-c>注释, <Ctrl-x>取消注释

EOF
}

function install_config_code_complete()
{
	cat >> ~/.vimrc << EOF

"插件: code_complete
"功能: 快速编辑代码
"用法: 快速建立main函数: 输入main后紧接着按<tab>键
"用法: 头文件插入预编译: 输入ff后紧接着按<tab>键
"用法: 快速插入系统头文件: is<tab>
"用法: 快速插入自定义头文件: in<tab>
"用法: 快速插入if条件: ife3<tab>
"用法: 快速插入switch条件: switch3<tab>
"用法: 快速插入while循环: while<tab>
"用法: 快速插入for循环: for<tab>
"用法: 函数参数补齐提示: 如输入【被调用函数名(】紧接着按<tab>键
"用法: 函数快速定义: 如输入【f3】<tab>表示定义一个三个参数函数
"用法: 快速切换目标: 插入模式下按<tab>键快速切换

EOF
}

function install_config_omnicppcomplete()
{
	mv  -v   ${HOME}/.vim/bundle/omnicppcomplete-0.41/after \
			 ${HOME}/.vim/
	mv  -v   ${HOME}/.vim/bundle/omnicppcomplete-0.41/autoload \
			 ${HOME}/.vim/
	rm  -rf  ${HOME}/.vim/bundle/omnicppcomplete-0.41

	cat >> ~/.vimrc << EOF

" 插件: omnicppcomplete
" 功能: 主要用该插件的结构体成员补全功能

EOF
}

#install offline plugins package
rm -rf ~/.vim; mkdir -p ~/.vim 2>/dev/null
tar -xzvf bundle.tar.gz -C ~/.vim

#below commented be installed online via github
check_network
check_retnot_exit ${LINENO} $? 0

check_permission

install_vim
check_retnot_exit ${LINENO} $? 0

#install_bundle	
install_config_bundle
check_retnot_exit ${LINENO} $? 0

install_ctags
check_retnot_exit ${LINENO} $? 0

#install_plugin_bundles
install_plugin_runtimepath
check_retnot_exit ${LINENO} $? 0

#install_plugin_github
install_common_vimrc
check_retnot_exit ${LINENO} $? 0

install_config_taglist
check_retnot_exit ${LINENO} $? 0

install_config_sourceexplorer
check_retnot_exit ${LINENO} $? 0

install_config_nerdtree
check_retnot_exit ${LINENO} $? 0

install_config_lookupfile
check_retnot_exit ${LINENO} $? 0

install_config_rainbow
check_retnot_exit ${LINENO} $? 0

install_config_indentline
check_retnot_exit ${LINENO} $? 0

install_config_minibufexpl
check_retnot_exit ${LINENO} $? 0

install_config_mark
check_retnot_exit ${LINENO} $? 0

install_config_comments
check_retnot_exit ${LINENO} $? 0

install_config_code_complete
check_retnot_exit ${LINENO} $? 0

install_config_omnicppcomplete
check_retnot_exit ${LINENO} $? 0

gcc -g vim_project_update.c -o vim_project_update.run -lpthread && \
	${SUDO} mv -v vim_project_update.run /usr/bin/

