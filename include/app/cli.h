/**
 * @file cli.h
 * @brief Interactive Serial Diagnostic Console / Command-Line Interface.
 * @author Harshavardhan (Open Source Embedded Systems Project)
 * @license Apache-2.0
 */

#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include "aegis_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Executes a single line command string and writes output to output buffer.
 *
 * @param[in]  cmd_line Input line string (e.g., "inject unbalance").
 * @param[out] output   Destination buffer for response string.
 * @param[in]  max_len  Maximum output buffer size.
 * @return aegis_status_t AEGIS_OK on success.
 */
aegis_status_t cli_execute(const char *cmd_line, char *output, size_t max_len);

#ifdef __cplusplus
}
#endif

#endif /* CLI_H */
