// liberty's SWIG declarations, %include'd into the le_tcl module (TCL_SWIG).
// These take and return plain C types; the procs in tcl/liberty.tcl wrap them.
// A function returning int returns 0 on success and 1 on failure, with the
// reason in liberty_last_error_cmd().
%{
int liberty_read_cmd(const char *files, const char *skip, int verbose);
int liberty_report_cmd(const char *library, const char *cells, int unsupported);
const char *liberty_last_error_cmd();
const char *liberty_last_result_cmd();
const char *liberty_last_messages_cmd();
%}

int liberty_read_cmd(const char *files, const char *skip, int verbose);
int liberty_report_cmd(const char *library, const char *cells, int unsupported);
const char *liberty_last_error_cmd();
const char *liberty_last_result_cmd();
const char *liberty_last_messages_cmd();
