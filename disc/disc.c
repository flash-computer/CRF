#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>

typedef uint32_t uint;
typedef int32_t sint;

#define DEF_DELTA 0
#define DEF_STEPS 4
#define UZNOT (~((uint)0x0))

typedef struct ppm
{
	char type;
	uint width;
	uint height;
	uint maxval;
} ppm;

sint str_to_num(char *src, FILE *filesrc, int allow_eof)
{
	uint num = 0;
	sint sign = 1;
	int i=0;
	if(src)
	{
		while(i=(*(src++)))
		{
			if((i>'9' || i<'0') && i!='-')
			{
				return num;
			}
			if(i == '-')
			{
				sign *= -1;
				continue;
			}
			num *= 10;
			num += i-'0';
		}
	}
	else
	{
		if(!filesrc)
		{
			filesrc = stdin;
		}
		while(1)
		{
			i = getc(filesrc);
			if(i == EOF)
			{
				if(allow_eof)
				{
					return num;
				}
				fputs("EOF found, was expecting whitespaces\n", stderr);
				exit(1);
			}
			if((i>'9' || i<'0') && i!='-')
			{
				ungetc(i, stdin);
				return num;
			}
			if(i == '-')
			{
				sign *= -1;
				continue;
			}
			num *= 10;
			num += i-'0';
		}
	}
	return num * sign;
}

void next_line(int allow_eof)
{
	int readchar = 0;
	while(1)
	{
		readchar = getc(stdin);
		if(readchar == EOF)
		{
			if(allow_eof)
			{
				return;
			}
			fputs("EOF found, was expecting whitespaces\n", stderr);
			exit(1);
		}
		if(readchar == '\n')
		{
			return;
		}
		fputc(readchar, stderr);
	}
}

void exhaust_ws(int allow_eof)
{
	int readchar = 0;
	while(1)
	{
		readchar = getc(stdin);
		if(readchar == EOF)
		{
			if(allow_eof)
			{
				return;
			}
			fputs("EOF found, was expecting whitespaces\n", stderr);
			exit(1);
		}
		if((readchar != '\n') && (readchar != ' ') && (readchar != '\t'))
		{
			ungetc(readchar, stdin);
			return;
		}
	}
}

ppm exhaust_format()
{
	ppm fmt;
	int readchar = 0;
	int progress=0;
	int flags = 0;

	exhaust_ws(0); // Ignore whitespaces
	while(readchar = getc(stdin))
	{
		if(readchar == EOF)
		{
			fputs("EOF found, was parsing format\n", stderr);
			exit(1);
		}
		else if(readchar == '#')
		{
			fputs("COMMENT: ",stderr);
			next_line(0);
			fputs("#endofcomment\n",stderr);
		}
		else
		{
			switch(progress)
			{
				case 0:
				{
					if(readchar == 'P')
					{
						readchar = getc(stdin);
						if(readchar == EOF)
						{
							fputs("Unexpected EOF in place of type\n", stderr);
							exit(1);
						}
						fmt.type = readchar;
						if((fmt.type != '6') && (fmt.type != '5'))
						{
							//fprintf(stderr, "%u(%u)!=%u<<<\n", readchar, fmt.type, '5');
							goto err_unexp;
						}
						progress++;
					}
					else
					{
						goto err_unexp;
					}
					break;
				}
				case 1:
				{
					ungetc(readchar, stdin);
					fmt.width = str_to_num(NULL, NULL, 0);
					readchar = getc(stdin);
					if((readchar != '\n') && (readchar != ' ') && (readchar != '\t'))
					{
						goto err_unexp;
					}
					ungetc(readchar, stdin);
					progress++;
					break;
				}
				case 2:
				{
					ungetc(readchar, stdin);
					fmt.height = str_to_num(NULL, NULL, 0);
					readchar = getc(stdin);
					if((readchar != '\n') && (readchar != ' ') && (readchar != '\t'))
					{
						goto err_unexp;
					}
					ungetc(readchar, stdin);
					progress++;
					break;
				}
				case 3:
				{
					ungetc(readchar, stdin);
					fmt.maxval = str_to_num(NULL, NULL, 0);
					readchar = getc(stdin);
					if((readchar != '\n') && (readchar != ' ') && (readchar != '\t'))
					{
						goto err_unexp;
					}
					ungetc(readchar, stdin);
					progress++;
					next_line(0);
					goto fin;
				}
				default:
					goto err_unexp;
			}
		}
		exhaust_ws(0);
	}

	fin:
	return fmt;

	err_unexp:
	fputs("Unexpected input in format parsing", stderr);
	exit(1);
}

int main(int narg, char **args)
{
	uint steps = DEF_STEPS;
	sint delta = DEF_DELTA;
	float divfac = 1;
	uint newmaxval = 0;
	uint shf=0;
	uint bytesize = 1;
	uint pixel_size = 1;
	ppm fmt = exhaust_format();

	int readchar = 0;

	if(narg > 1)
	{
		if(args[1][0] != 'd')
		{
			steps = str_to_num(args[1], NULL, 0);
		}
	}
	if(narg > 2)
	{
		if(args[2][0] != 'd')
		{
			delta = str_to_num(args[2], NULL, 0);
		}
	}

	if(fmt.maxval > 65535 || (!(fmt.maxval)))
	{
		fputs("Maxval out of bounds\n", stderr);
		exit(1);
	}
	if(fmt.maxval > 255)
	{
		bytesize = 2;
	}
	if(steps > fmt.maxval)
	{
		steps = fmt.maxval+1;
	}
	if(!steps)
	{
		steps = fmt.maxval+1;
	}

	// Irfanview apparently doesn't like ppm files with a maxval of 1 or pgm files with a maxval of 0
	if(steps < 3)
	{
		shf = 1;
	}

	newmaxval = ((steps-1)<<shf);
	fprintf(stdout, "P%c\n%u %u\n%u\n", fmt.type, fmt.width, fmt.height, (newmaxval)?(newmaxval):2);

	divfac = ((float)(fmt.maxval+1))/((float)steps);
	divfac = (divfac)?divfac:1;

	switch(fmt.type)
	{
		case '6':
			pixel_size = 3;
			break;
		default:
			pixel_size = 1;
			break;
	}
	//fprintf(stderr, "PS: %u, BS: %u, DF: %f, DL: %d, ST: %u, MX: %u\n", pixel_size, bytesize, divfac, delta, steps, fmt.maxval);
	//exit(0);

	if(!(fmt.height && fmt.width))
	{
		fputs("Invalid height or width\n", stderr);
	}

	for(size_t i=0; i<fmt.width; i++)
	{
		for(size_t j=0; j<fmt.height; j++)
		{
			for(size_t k=0; k<pixel_size; k++)
			{
				sint val = 0;
				for(size_t l=0; l<bytesize; l++)
				{
					readchar = getc(stdin);
					if(readchar == EOF)
					{
						fprintf(stderr, "Unexpected EOF during discretization after %u entries(%u, %u).\n", i*fmt.height + j, i, j);
						exit(1);
					}
					val <<= 8;
					val |= (readchar & 0xFF);
				}
				val += delta;
				val = (val<0)?0:(val>fmt.maxval)?fmt.maxval:val;
				//if(i==0 && j==0) fprintf(stderr, "Val: %u, %f\n", val, val/divfac);
				val = ((sint)(val/divfac))<<shf;
				for(size_t l=0; l<bytesize; l++)
				{
					putc((char)(val & 0xFF), stdout);
					val >>= 8;
				}
			}
		}
	}

	exit(0);
}
