#!/bin/bash

set -e      #任何命令失败就退出脚本
set -u      #使用未定义变量时报错
set -o pipefail      #管道中任何命令失败都视为失败
set -h      #禁用历史扩展

echo "1.演示echo"
echo "Hello shell"
echo ""

echo "演示多行文本"
echo "<HTML>
    <HEAD>
                <TITLE>Page Title</TITLE>
    </HEAD>
    <BODY>
        Page body.
    </BODY>
</HTML>"        #多行文本包括换行文本要放在引号中
echo ""

#关于-n的参数
echo "关于-n的参数"
echo -n hello world     #取消末尾的回车符，使下一个提示符紧跟在输出内容后面
echo "下一个提示符"

echo a;echo b
echo -n a;echo b        #让两个echo输出连在一起
echo ""

#关于-e的参数
#-e使\n解释为换行符
echo "关于-e的参数"
echo "Hello\nWorld"     #双引号
echo -e 'Hello\nWorld'   #单引号
echo ""

echo "2.command演示"
#使用子shell
echo "准备进入test文件夹"  
echo "当前目录: $(pwd)"


# 在子shell中执行，不影响当前shell的目录
(
    echo "子shell中..."
    if command cd ./test; then     #一般不用这么麻烦，这里只做演示。command一般确保运行的是真正的cd命令，而不是可能被重定义的函数
        echo "成功进入test文件夹"
        echo "子shell当前目录: $(pwd)"
    else
        echo "无法进入test文件夹"
    fi
)

# 父shell目录不变
echo "返回父shell,当前目录: $(pwd)"
echo ""

echo "3.演示基础的 ls -l"
#创建文件
touch file1.txt file2.txt file3.txt 
mkdir dir1 dir2 dir3

echo "=== 查看详细列表 (ls -l) ==="
ls -l
echo ""          

# 在这里可以添加其他演示命令...
# 例如: ls -lh, ls -lt, 等等

read -p "按回车键清理临时文件并退出..." 

echo ""
echo "=== 清理临时文件 ==="

# 删除创建的文件和目录
rm -f file1.txt file2.txt file3.txt
rm -rf dir1 dir2 dir3
echo ""

echo "4.演示 \的用法"
echo foo bar
echo foo\
bar
echo ""

echo "5.演示不同参数的区分"
echo foobar
echo foo bar
echo ""

echo "6.演示分号"
echo "第一个命令";echo "第二个命令";echo "第三个命令"
echo ""

echo "Hello"
echo "World"
echo "Hello";echo "World"
echo ""

echo "7.演示&&"
echo ""

if mkdir test && cd test; then
    echo "成功创建test目录并成功进入"
    echo "当前目录: $(pwd)"
    echo ""
    
    read -p "按回车清除文件"
    echo ""
    
    echo "===清除临时文件==="
    cd .. && rm -rf test
    echo "清理完成"
else
    echo "出现错误:无法创建或进入test目录"
fi

echo ""
echo "8.演示||"
cd /non/test || echo "目录不存在"   #“||”通常用作错误检测
echo ""

echo "9.演示type"
type echo       #echo是内部命令
type ls         #ls是外部程序(/bin/ls)

echo ""
type type       #这可以看出type本身也是内置命令

echo ""
type -a echo    #查看一个命令的所有定义，用type -a ..。这段代码可以看出echo既是内置命令，也有对应的外部程序
echo ""

#type命令的-t参数，可以返回一个命令的类型：别名（alias），关键词（keyword），函数（function），内置命令（builtin）和文件（file）
type -t bash
type -t if
echo ""

echo "10.演示shift命令"
echo "一共输入了 $# 个参数"
echo ""

# 使用正确的判断条件
while [ $# -gt 0 ]; do      #$#是传递给脚本或函数的参数个数，-gt是大于(greater than)的缩写,0指数值0
    echo "剩下 $# 个参数"
    echo "参数：$1"
    shift
done
echo ""

echo "11.演示exit"
echo "进入子shell"
(
    echo "子shell开始"
    echo "执行:exit 0(请对比代码与输出,观察exit后是否显示)"
    exit 0
    echo "这行不会显示"
)
echo ""

echo "回到主shell,当前目录:$(pwd)"
echo ""

echo "12.演示read存入变量"
#单个值
echo -n "输入一些文本>"
read text
echo ”输入的文本:$text“
echo ""

#多个值
echo ""
echo 请输入你的名和姓
read FN LN
echo "Hi! $LN, $FN !"
echo ""

echo "13.演示read读取文件内容"
echo "进入子shell"
(
    echo "子shell开始"
    filename='test/test1.txt' 
    while read myfile
    do
        echo "$myfile"
    done < $filename
    #done命令后面的定向符<，将文件内容导向read命令，每次读取一行，存入变量myfile，直到文件读取完毕
)
echo "现在在主shell中,当前目录:$(pwd)"
echo ""

echo "14.演示关于-p的参数"
read -p "输入任意值>"
echo "REPLY = '$REPLY'"
echo ""

echo "15.演示关于-a的参数"
echo "请输入三个名字（用空格分隔），例如: 孔子 老子 庄子"
read -a people
echo "数组的第三个元素是: ${people[2]}"
echo ""

echo "16.演示关于-n的参数"
echo "请输入最多有三个字符的词"
read -n 3 letter
echo "这个词是："
echo  $letter
echo ""

echo "17.演示关于set -x的命令"
echo "进入子shell"
(
    set -x
    echo bar        #运行是会看见在输出bar前会有+ echo bar，其中echo bar 就是将要执行的命令
)
echo "现在在主shell中,当前目录为:$(pwd)"
echo ""

echo "18.演示关于波浪先扩展"
echo ~
echo ""

echo ~/bash

echo ~none      #如果～user是不存在的用户名，则波浪号扩展不起作用

echo ~+         #～+会扩展成当前所在的目录，等同于pwd
echo ""

echo "19.演示关于？字符扩展"
#查找所有？的文件
echo "进入子shell"
(
    cd ./test
    echo "演示单？"
    ls ?.txt
    echo ""

    echo "演示双？"       
    ls ??.txt
    echo ""

    echo "演示多？"
    ls ???.txt||true          #没有abc.txt，不会发生扩展
)
echo "现在在主shell中,当前目录是:$(pwd)"
echo ""

echo "20.演示关于*字符扩展"
echo "进入子shell"
(
    cd ./test
    ls *.txt        #存在a.txt,b.txt,av.txt
    echo ""

    ls *            #查找当前目录所有文件
    echo ""

    ls a*.txt       #查找a？.txt文件。因此输入内容没有b.txt
    #匹配隐藏文件需要写成.*
    #与？一样，只会扩展存在的文件
)
echo "现在在主shell中,当前目录是:$(pwd)"
echo ""

echo "21.演示关于方括号扩展"
echo "进入子shell"
(
    cd ./test
    ls [ab].txt         #存在a.txt,b.txt
    echo ""

    ls [cd].txt||true         #没有c.txt,d.txt
    echo ""

    ls [ac].txt         #有a.txt 
    echo ""
)
echo "现在在主shell,当前目录是:$(pwd)"
echo ""

echo "22.演示关于大括号扩展"
echo {1,2,3}
echo ""

echo d{a,e,i,o}g
echo ""

echo "演示注意："
echo "进入子shell"
(
    cd ./test
    ls {a,b,c}.txt||true
)
echo "现在在主shell,当前目录是:$(pwd)"
echo ""

echo "不能有空格"
echo {1 , 2}
echo ""

echo "嵌套"
echo {j{p,pe}g,png}
echo ""

echo "与其他模式连用"
echo /bin/{cat,b*}
echo ""

echo "拓展"
echo {a..d}
echo ""
echo "逆序"
echo {d..a}
echo ""

#如果遇到无法理解的简写就会原样输出，不会扩展
echo {a1..3c}
echo ""

echo "嵌套使用"
echo .{mp{3..4},m4{a,b,p,v}}
echo ""

echo "for循环"
echo "进入子shell"
(
    for i in {1..4}
    do
        echo $i
    done
)
echo "现在在主shell,当前目录是:$(pwd)"
echo ""

echo "23.演示变量扩展"
shell=""没有没有什么呢
echo $shell
echo ""

echo "24.演示子命令扩展"
echo $(date)    #显示世界
date            #也可以这么用
echo ""

echo "25.演示算术扩展"
echo $((2+2))
echo ""

echo "26.演示字符类"
echo [[:upper:]]*       #输出所有大写字母开头的文件名
echo [[:lower:]]*       #输出所有小写字母开头的文件名
echo [![:digit:]]*      #输出所有不以数字开头的文件名
echo ""

echo "27.演示注意点"
echo "进入子shell"
(
    cd ./test
    ls a*.txt           #先将a*扩展成av.txt，再执行ls av.txt
)
echo "现在在主shell,当前目录是:$(pwd)"
echo ""

echo r*                 #不存在r开头的文件名 
echo ""

ls */*.txt
echo ""

if  touch 'fo*';then    #建立文件名为fo*的文件
    ls                  #查看当前目录的文件
    echo ""
    
    read -p "按回车清除文件"
    echo ""
    
    echo "===清除临时文件==="
    rm -r fo*           #这会清理所有fo开头的文件
    echo "清理完成"
else
    echo "出现错误:无法创建fo*文件"
fi
echo ""

echo "28.演示量词语法"
shopt -s extglob    #开启extglob

echo "进入子shell"
(
    cd ./test
    ls av?(.)txt       #匹配零个或一个点
    echo ""

    ls ab?(def)        #匹配零个或一个def
    echo ""

    ls av@(.txt|.php)   #@(.txt|.php)匹配文件有且只有一个.txt或.php后缀名
    echo ""

    ls av+(.txt)        #匹配文件有一个或多个.txt后缀名
    echo ""

    ls a!(b).txt        #!(b)表示匹配单个字母b以外的任意内容，即除ab.txt以外，其他文件名都能匹配
    echo ""
)
echo "现在在主shell,当前目录是:$(pwd)"
echo “”

echo "29.演示运行shopt命令"
echo "演示dotglob参数"
echo "进入子shell"
(
    cd ./test
    
    echo "正常情况 - 不显示隐藏文件"
    ls *
    
    echo "打开dotglob - 显示隐藏文件"
    shopt -s dotglob
    ls *
)
echo "现在在主shell,当前目录是:$(pwd)"
echo ""

echo "演示nullglob参数"
(
    rm b*||true       #当前目录没有b开头的文件名，使b*不会发生文件名扩展

    shopt -s nullglob
    rm b*||true       #没有b*匹配的文件名，所以rm b* 扩展成了rm，导致报错变成“缺少操作数”
)
echo ""

#echo "演示failglob参数"
#(
#    shopt -s failglob
#    rm b*              #由于b*不匹配任何文件名，Bash直接报错了，不让rm命令去处理
#)
#echo ""

echo "演示nocaseglob参数"
shopt -s nocaseglob
ls ./test*
echo ""

echo "演示globastar参数"
(
    cd ./test
    ls *.txt */*.txt
)
echo ""

echo "30.演示反斜杠"
echo \$date
echo \\         #输出反斜杠

echo a\tb||true     #直接输出不可打印字符不能正确解释，必须放在引号中，然后使echo命令的-e参数
echo -e "a\tb"     
echo ""

#mv \
#/path/to/foo \
#/path/to/bar 

#等同于mv/path/to/foo /path/to/bar

echo "演示单引号"
echo '*'
echo ""

echo '$USER'
echo ""

echo '$((2+2))'
echo ""

echo '$(echo foo)'
echo ""

echo "关于在单引号中的转义"
echo $'it\'s'       #由于反斜杠在单引号里面变成了普通字符，所以如果单引号之中，还要使用单引号，不能使用转义，需要在外层的单引号前面加上一个美元符号（$），然后再对里层的单引号转义。
echo "it's"         #这样更合理
echo ""

echo "31.演示双引号"
shell="Mike is a good boy"
echo "$shell"
echo "data"
echo ""

echo "I'd say:\"hello.\""       #$和'都保持特殊含义。$用来引用变量,'执行子命令
echo ""

echo "hello
world"
echo ""

ls "two words.txt"          #如果不加双引号就会被当作两个文件
echo ""

echo "32.Here文档"
cat<<_EOF_
<html>
<head>
    <title>
    The title of your page
    </title>
</head>

<body>
    Your page content goes here.
</body>
</html>
_EOF_
echo ""

echo "Here文档内部发生变量替换"
foo='hello world'
cat <<_example_           #如果不想发生变量替换，可以把Here文档的开始标记在单引号中。即将_example替换成'_example'
$foo
"$foo"
'$foo'
_example_
echo ""

echo "33.Here字符串"
cat <<< 'hi there'      #等同于echo 'hi there' | cat
echo ""

echo "使用md5sum"
md5sum <<< 'ddd'        #等同于echo 'ddd' | md5sum
echo ""

echo "34.Bash变量"
echo "查看所有的环境变量"
env                     #使用env或者printenv可以直接显示所有环境变量
echo ""

echo "查看单个环境变量"
printenv PATH
echo $PATH              #二者相同
echo ""

echo "自定义变量的例子"
a=z                             #变量a赋值为字符串z
echo "$a"
b="a string"                    #变量值包含空格，就必须放在引号里面
echo "$b"
c="a string and $b"             #变量值可以引用其他变量的值
echo "$c"
d="\t\ta string\n"              #变量值可以使用转义字符
echo "$d"
(
    cd ./test
    e=$(ls -s -l a.txt)             #变量值可以是命令的执行结果
    echo "$e"
)
f=$((5*7))                      #变量值可以是数学运算的结果
echo "$f"
echo ""

echo "重复赋值示例"
foo=1
foo=2
echo $foo                       #最后输出的是2而不是1
echo ""

echo "分号的使用"
foo=1;bar=2
echo $foo
echo $bar
echo ""

echo "小心使用$ 的示例"
_100=250
echo The total is $_100.00       #原意是输入$100，但Bash将$1解释成了变量(将就着用吧QAQ)
echo ""

echo "演示使用花括号"
a=foo
echo ${a}_file                  #如果不使用花括号回报错，可以自己尝试一下
echo ""

echo "35.特殊变量"
echo "关于\$?的用法"
(
    cd ./test
    echo $?           #如果执行成功就输出0,反之不成功
)
echo "关于\$$的用法"
echo $$
echo ""

echo "关于\$_的用法"
(
    cd ./test
    echo $_
)
echo ""

echo "关于\$0的用法"
echo $0
echo ""

echo "关于\$-的用法"
echo $-
echo ""

echo "36.演示declare"
declare         #不带参数会输出当前环境的所有变量
echo ""

echo "关于-i参数"
declare -i val1=12 val2=5
declare -i result
result=val1*val2
echo $result
echo ""

echo "关于-i的注意"
declare -i var=12
var=foo
echo $var       #可能会输出0或3或者其他值，但是不会报错
echo ""

echo "关于-u参数"
declare -u foo
foo=upper
echo $foo
echo ""

echo "关于-l参数"
declare -l jsi
jsi="OWPEJ"
echo "$jsi"
echo ""

echo "关于-p参数"
foo=hello
declare -p foo
echo ""         #读对于未定义变量的值会提示找不到，如果不提供变量名就会输出所有变量的信息

echo "37.演示let命令"
let foo=1+2
echo $foo
echo ""

let "bar = 1 + 2"   #如果参数表达式包含空格就要用引号
echo $bar
echo ""

let "v1=1" "v2=v1++"    #对多个变量赋值，赋值表达式之间使用空格分隔
echo $v1,$v2
echo ""

echo "38.字符串操作"
echo "获取字符串长度"
yousdl=wdfyoloyaml
echo ${#yousdl}
echo ""

echo "提取字串"
lijs=frogfootman
echo ${lijs:4:4}        #从四号位置开始的长度为4的子字符串
echo ${lijs:4}          #一直返回到字符串的结尾
echo ${lijs: -3:4}      #负号前面要空格
echo ${lijs: -7}        
echo ""

echo "搜索和替换"
echo "头部匹配"
palt=/home/cam/book/long.file.name
echo ${palt#/*/}        #匹配模式是/*/，其中*可以匹配任意数量的字符，所以最短匹配是/home/，最长匹配是/home/cam/book/。
echo ${palt##/*/}
echo ${palt##*/}        #这种可以删除文件路径的目录部分，只留下文件名
echo ${palt##*/}        #*/匹配目录部分，所以只返回文件名
echo ""

plone="555-4456-1414"
echo ${plone#*-}
echo ${plone##*-}       
echo ${plone#444}       #如果匹配不成功就返回原始字符串
echo ""

echo "尾部匹配"
pathx=/home/cam/book/long.file.name
echo ${pathx%.*}        #.*匹配模式是，其中*可以匹配任意数量的字符，所以最短匹配是.name，最长匹配是.file.name
echo ${pathx%%.*}
echo ${pathx%/*}        #这样写可以只留下目录部分，/*偏偏批批匹配文件名部分，所以只返回目录部分
echo ""

pkone="55-456-1414"
echo ${pkone%-*}        #如果匹配不成功就返回原始字符串
echo ${pkone%%-*}
echo ""

echo "任意位置匹配"
ppth=/home/cam/foo/foo.name
echo ${ppth/foo/bar}
echo ${ppth/foo/bar}        #这个例子前一个命令只替换了第一个foo，后一个命令将两个foo都替换了
echo -e ${ppth//:/'\n'}     #这个例子中，-e参数表示替换后的字符串的、n字符，解释为换行符
echo ""

poone="555-456-1414"        #模式部分可以使用通配符
echo ${poone/5?4/-}         #这个例子将5-4替换成-
echo ${ppth/.*/}            #第二个斜杠后面的string部分省略了，所以模式。*匹配的部分.name被删除后返回
echo ""

echo "改变大小写"
sjile=heLLo
echo ${sjile^^}
echo ${sjile,,}
echo ""

echo "39.演示算术表达式"
((foo=5+5))
echo $foo
i=0
echo $i
echo "后缀"
echo $((i++))               #先返回值，执行echo命令再进行自增运算
echo $i
echo "前缀"
echo $((++i))               #先进行自增运算，再返回值执行echo米命令
echo $i
echo "使用()改变运算顺序"
echo $(((2+3)*4))
echo ""

echo "数值的进制"
echo $((0xff))              #十六进制
echo $((2#1111111))         #二进制
echo ""

echo "位运算"               
echo $((16>>2))             #演示右移运算符
echo $((17&3))              #二进制运算结果
echo $((17|3))
echo $((17^3))
echo ""

echo "逻辑运算"
echo $((3>2))
echo $(((3>2)||(4<=1)))
echo ""

echo "三元运算符"           #使用类似于if/then/else
a=0
echo $((a<1 ? 1 : 0))
echo ""

echo "演示赋值运算"
echo $((wdjio=1))
echo $wdjio
echo ""

echo "演示赋值运算符"
wdjiosa=5
echo $((wdjiosa*=2))
echo $(( a<1 ? (a+=1) : (a-=1)))        #在表达式内部赋值，可以放在圆括号中，否则会报错
echo ""

echo "演示求值运算"
echo $((dwsjio=1 + 2,3*4))
echo $dwsjio
echo ""

echo "演示expr命令"
expr 3+2
sljdi=3
expr $sljdi+2
echo ""

echo "演示let命令"
let siodj=2+3               #不能有空格
echo $siodj
echo ""