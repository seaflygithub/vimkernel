#!/bin/bash

#工程路径，绝对路径
dir_projroot="${1}"

function project_cleanold()
{
	cd ${dir_projroot}
	echo "will delete obj files:"
	ls -shl cscope.* *tags* 2>/dev/null
	rm -rf cscope.* *tags*
	echo "delete obj files complete"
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

	# create project tags
	ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p

	# create system tags
	ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p \
		-f ~/.vim/systags /usr/include /usr/local/include
}

function project_generate4lookupfile()
{
	cd ${dir_projroot}
	#运行vim之前，需要生成cscope.out、tags、filenametags
	#生成filenametags，用于快速查找文件，vim内使用:LookupFile命令查找
	echo '!_TAG_FILE_SORTED  2  /2=foldcase' > ${dir_projroot}/filenametags
	find . -not -regex '.*\.\(png\|gif\|o\|elf\|bin\)' -type f -printf "%f\t%p\t1\n" | sort -f >> filenametags
}


if [ $# -lt 1 ];then
	echo "  usage:${0} <project_abs_dir>"
	echo "  usage:${0} <clean> <proj_abs_dir>"
	echo "example:cd project_dir ; ${0} \`pwd\`"
	echo "example:${0} clean \`pwd\`"
	exit 1
fi

if [ $# -eq 2 ];then
	flag_clean="$1"
	flag_dir="$2"

	if [ "$1" = "clean" ];then
		dir_projroot="$2"
		project_cleanold
		exit 0
	else
		echo "  usage:${0} <clean> <proj_abs_dir>"
		echo "example:${0} clean \`pwd\`"
		exit 1
	fi
fi

echo "call project_cleanold ..."
project_cleanold
# /usr/bin/vim_tags2path.run 1 ${dir_projroot}
echo "call project_cleanold complete!" 

echo "call project_generate4cscope ..."
project_generate4cscope
echo "call project_generate4cscope complete!" 

echo "call project_generate4ctags ..."
project_generate4ctags
# /usr/bin/vim_tags2path.run 0 ${dir_projroot}
echo "call project_generate4ctags complete!" 

echo "call project_generate4lookupfile ..."
project_generate4lookupfile
echo "call project_generate4lookupfile complete!" 

