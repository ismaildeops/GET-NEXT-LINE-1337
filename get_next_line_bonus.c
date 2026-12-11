/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ilaakoub <ilaakoub@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/20 08:24:38 by ilaakoub          #+#    #+#             */
/*   Updated: 2026/11/20 08:24:42 by ilaakoub         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

static char	*join_free(char *save, char *buffer, size_t *len,
		size_t *capacity)
{
	char	*tmp;
	size_t	chunk_len;
	size_t	needed;

	chunk_len = ft_strlen(buffer);
	needed = *len + chunk_len + 1;
	if (needed > *capacity)
	{
		while (*capacity < needed)
			*capacity *= 2;
		tmp = malloc(*capacity);
		if (!tmp)
			return (ft_free(&save));
		tmp[0] = '\0';
		ft_strlcat(tmp, save, *capacity);
		free(save);
		save = tmp;
	}
	ft_strlcat(save + *len, buffer, chunk_len + 1);
	*len += chunk_len;
	return (save);
}

static char	*read_to_save(int fd, char *save, char *buffer)
{
	ssize_t		bytes_read;
	size_t		len;
	size_t		capacity;
	int			newline;

	len = ft_strlen(save);
	capacity = len + 1;
	newline = has_newline(save);
	bytes_read = 1;
	while (save && !newline && bytes_read > 0)
	{
		bytes_read = read(fd, buffer, BUFFER_SIZE);
		if (bytes_read <= 0)
			break ;
		buffer[bytes_read] = '\0';
		save = join_free(save, buffer, &len, &capacity);
		newline = has_newline(buffer);
	}
	free(buffer);
	if (bytes_read == -1 || !save)
		return (ft_free(&save));
	return (save);
}

static char	*extract_line(char *save)
{
	char	*line;
	int		i;
	int		len;

	len = 0;
	while (save[len] && save[len] != '\n')
		len++;
	if (save[len] == '\n')
		len++;
	line = malloc(len + 1);
	if (!line)
		return (NULL);
	i = 0;
	while (i < len)
	{
		line[i] = save[i];
		i++;
	}
	line[i] = '\0';
	return (line);
}

static char	*update_save(char *save, int i)
{
	char	*new_save;
	int		save_len;
	int		j;

	save_len = ft_strlen(save);
	new_save = malloc(save_len - i + 1);
	if (!new_save)
		return (ft_free(&save));
	j = 0;
	while (j < save_len - i)
	{
		new_save[j] = save[j + i];
		j++;
	}
	new_save[j] = '\0';
	free(save);
	return (new_save);
}

char	*get_next_line(int fd)
{
	static char	*save[1048576];
	char		*buffer;
	char		*line;

	if (BUFFER_SIZE <= 0 || fd < 0 || fd >= 1048576)
		return (NULL);
	if (!save[fd])
		save[fd] = ft_strjoin("", "");
	buffer = malloc((size_t)BUFFER_SIZE + 1);
	if (!save[fd] || !buffer)
	{
		free(buffer);
		return (ft_free(&save[fd]));
	}
	save[fd] = read_to_save(fd, save[fd], buffer);
	if (!save[fd] || save[fd][0] == '\0')
		return (ft_free(&save[fd]));
	line = extract_line(save[fd]);
	if (!line)
		return (ft_free(&save[fd]));
	save[fd] = update_save(save[fd], ft_strlen(line));
	if (!save[fd])
		return (ft_free(&line));
	return (line);
}
