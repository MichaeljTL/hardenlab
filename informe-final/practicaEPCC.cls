\NeedsTeXFormat{LaTeX2e}
\ProvidesClass{practicaEPCC}[2024/05/01 Practicas EPCC]
\LoadClass[a4paper, twoside, 10pt]{article}

\RequirePackage[margin=1in]{geometry}
\RequirePackage{fancyhdr}
\RequirePackage{graphicx}
\RequirePackage[spanish]{babel}
\RequirePackage{amsmath} 
\RequirePackage{tikz} 
\RequirePackage{natbib}
\RequirePackage{float}
\RequirePackage{listings} % Paquete para incluir código fuente
\usepackage{xcolor} % Para definir colores
% Ajustes de espacio para el encabezado
\setlength{\headheight}{30pt} % Altura del encabezado
\setlength{\headsep}{30pt} % Espacio entre el encabezado y el texto

\lstdefinestyle{pythonStyle}{
    language=Python,
    basicstyle=\ttfamily\small,
    keywordstyle=\color{blue},
    stringstyle=\color{orange},
    commentstyle=\color{green},
    numbers=left,
    numberstyle=\tiny\color{gray},
    stepnumber=1,
    frame=single,
    rulecolor=\color[gray]{0.6},
    backgroundcolor=\color[gray]{0.95},
    breaklines=true,
    morekeywords={import, def, class, return, lambda, assert}
}

% Datos del curso
\newcommand{\school}[1]{\gdef\@school{#1}}
\newcommand{\course}[1]{\gdef\@course{#1}}
\newcommand{\professor}[1]{\gdef\@professor{#1}}
\newcommand{\authorTwo}[1]{\gdef\@authorTwo{#1}}
\newcommand{\authorThree}[1]{\gdef\@authorThree{#1}}

% Inicialización de datos del curso
\course{}
\school{}
\professor{}

% Carátula
\newcommand{\makeCover}{
    \thispagestyle{empty}
    \begin{center}
        {\Large\bfseries UNIVERSIDAD NACIONAL DE SAN AGUSTÍN \par}
        \vskip 1.4em
        {\LARGE\bfseries FACULTAD DE INGENIERÍA DE PRODUCCIÓN Y SERVICIOS \par}
        \vskip 1.4em
        {\LARGE\bfseries ESCUELA PROFESIONAL DE CIENCIA DE LA COMPUTACIÓN \par}
        \vskip 1.4em
        {\LARGE\bfseries \@course \par}
        \vskip 1.4em
        \begin{figure}[H]
            \centering
            \includegraphics[width=0.3\linewidth]{logos/UNSA_logo_solo.png}
        \end{figure}
        \vskip 0.5em
        {\Large\bfseries \@title \par}
        \vskip 1.0em
        {\Large\bfseries Docente: \par}
        \vskip 0.5em
        {\Large \@professor \par}
        \vskip 1.5em
        {\Large\bfseries Semestre: \par}
        \vskip 0.5em
        {\Large X \par}
        \vskip 1.5em
        {\Large\bfseries Presentado por: \par}
        \vskip 0.5em
        {\Large \@author \par}
        \vskip 0.5em
        %{\Large \@authorThree \par}
        \vskip 0.5em
        %{\Large \@authorTwo \par}
        \vskip 5.0em        
        {\bfseries Arequipa - Perú \par}
        \vskip 0.5em
        {2026 \par}
    \end{center}
    \newpage
}

% Redefinición de \maketitle
\renewcommand{\maketitle}{%
  \begin{center}
    {\LARGE\bfseries \par}
    \vskip 0.5em
    %{\large \@author \par}
    %\vskip 0.5em
    %{\large \@date \par}
  \end{center}
}

% Configuración del encabezado
\pagestyle{fancy}
\fancyhf{}
\fancyhead[L]{\includegraphics[scale=0.3]{logos/LOGO_UNSA.png}}
\fancyhead[C]{\footnotesize Universidad Nacional de San Agustín de Arequipa \\ \@school \\ \textbf{\@course}}
\fancyhead[R]{\includegraphics[scale=0.08]{logos/logo Escuela.png}}

% Línea después del encabezado
%\renewcommand{\headrulewidth}{0.4pt} % Grosor de la línea
%\renewcommand{\headrule}{\hbox to\headwidth{\color{black}\leaders\hrule height \headrulewidth\hfill}}

% Configuración del pie de página
\fancyfoot[L]{\footnotesize \@professor}
\fancyfoot[C]{\@course}
\fancyfoot[R]{\thepage}


\ProcessOptions\relax