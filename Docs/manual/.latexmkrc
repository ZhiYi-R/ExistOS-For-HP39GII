# latexmk configuration for ExistOS-For-HP39GII XeLaTeX + xeCJK manuals
$pdf_mode = 5;
$xelatex = 'xelatex -interaction=nonstopmode -halt-on-error -synctex=1 %O %S';
$out_dir = 'build';
$max_repeat = 4;
