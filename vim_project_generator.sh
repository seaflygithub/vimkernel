#!/bin/bash

if [ $# -ne 1 ];then
	echo "  usage:${0} <project_abs_dir>"
	echo "example:cd project_dir ; ${0} \`pwd\`"
	exit 1
fi

#工程路径，绝对路径
dir_projroot="${1}"

function project_cleanold()
{
	cd ${dir_projroot}
	rm -rf cscope.* *tags*
}

function project_generate4cscope()
{
	cd ${dir_projroot}
	find ./ -name "*.h" \
		-o -name "*.c" \
		-o -name "*.txt" \
		-o -name "*.sh" \
		-o -name "*.asm" \
		-o -name "*.lds" \
		-o -name "*.S" | sort > cscope.files
	cscope -Rbq -i cscope.files
	#vim内使用:cs help命令获取find操作帮助
}

function project_generate4ctags()
{
	cd ${dir_projroot}
	#运行vim之前，需要生成cscope.out、tags、filenametags
	#ctags -R --c-kinds=+px --fields=+iaS --extra=+q
	ctags -R --c++-kinds=+px --fields=+iaS --extra=+q
}

function project_generate4lookupfile()
{
	cd ${dir_projroot}
	#运行vim之前，需要生成cscope.out、tags、filenametags
	#生成filenametags，用于快速查找文件，vim内使用:LookupFile命令查找
	echo '!_TAG_FILE_SORTED  2  /2=foldcase' > ${dir_projroot}/filenametags
	find . -not -regex '.*\.\(png\|gif\|o\|elf\|bin\)' -type f -printf "%f\t%p\t1\n" | sort -f >> filenametags
}

echo "call project_cleanold ..."
project_cleanold
echo "call project_cleanold complete!" 

echo "call project_generate4cscope ..."
project_generate4cscope
echo "call project_generate4cscope complete!" 

echo "call project_generate4ctags ..."
project_generate4ctags
echo "call project_generate4ctags complete!" 

echo "call project_generate4lookupfile ..."
project_generate4lookupfile
echo "call project_generate4lookupfile complete!" 

