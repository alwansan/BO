import {execFileSync} from "node:child_process";
import {fileURLToPath} from "node:url";
// Verify only an exact lab workflow entry in the checked-out Git tree.
// Sparse checkout does not need to materialize the workflow file.
export function verifyWorkflowTreePin(path, expected) {
 if(!/^\.github\/workflows\/black-qa-emulator-[a-z0-9-]+\.yml$/.test(path))throw Error("exact lab workflow path required");
 if(!/^[0-9a-f]{40}$/.test(expected))throw Error("exact blob SHA-1 required");
 const env={...process.env,GIT_NO_LAZY_FETCH:"1",GIT_NO_REPLACE_OBJECTS:"1",GIT_TERMINAL_PROMPT:"0",GIT_OPTIONAL_LOCKS:"0"};
 const cwd=fileURLToPath(new URL("../../",import.meta.url));
 const actual=execFileSync("git",["ls-tree","HEAD","--",path],{cwd,env,encoding:"utf8",timeout:5000,maxBuffer:4096});
 if(actual!==`100644 blob ${expected}\t${path}\n`)throw Error("pinned workflow tree identity mismatch");
}
