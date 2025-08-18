command! VimProjectReload call VimProject_Reload()
function! VimProject_Reload()
    cscope reset
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_00
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_01
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_02
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_03
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_04
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_05
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_06
    cscope add /home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_cscope_07
    set tags=
    set tags+=output_ctags_00
    set tags+=output_ctags_01
    set tags+=output_ctags_02
    set tags+=output_ctags_03
    set tags+=output_ctags_04
    set tags+=output_ctags_05
    set tags+=output_ctags_06
    set tags+=output_ctags_07
    let g:LookupFile_TagExpr='"/home/rlk/Desktop/vimkernel/linux-xlnx-master/vim_project/output_filenametags"'
    echo "[vimkernel] vim project tags/cscope database reload complete !!!"
    return 0
endfunction
