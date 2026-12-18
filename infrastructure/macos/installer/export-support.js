// SPDX-License-Identifier: MIT
// JXA uses stock macOS Foundation; no Python or additional runtime is required.
ObjC.import('Foundation');
function run(argv) {
    const home=argv[0], destination=argv[1];
    function read(path) {
        const value=$.NSString.stringWithContentsOfFileEncodingError(path,$.NSUTF8StringEncoding,null);
        return ObjC.unwrap(value) || '';
    }
    const allowed=['time','event','component','vendor','module','build','session','event_sequence','operation','success','ready','reason','phase','result','duration_ms','snapshot_ms','persist_ms','menu_ms','header_ms'];
    const laneStatuses=new Set([
        'sequence-unavailable','timeline-native-write-unavailable','timeline-unavailable',
        'media-pool-item-unavailable','media-pool-item-type-unsupported','timeline-owner-identity-unavailable',
        'media-pool-metadata-accessor-unavailable','media-pool-metadata-uninitialized',
        'media-pool-metadata-preparation-rejected','media-pool-metadata-unavailable',
        'media-pool-metadata-read-failed','manifest-read','manifest-absent'
    ]);
    const records=[];
    const timingEvents={
        'timeline.paint.timing':['scene_render','composition','total'],
        'timeline.layout.timing':['prepare','native_resize','observe','remap','total'],
        'timeline.vertical-drag.paint-probe':['input_to_paint','cpu_paint'],
        'ui.responsiveness':['event_loop_lateness','input_to_paint_dispatch','layout_to_next_turn','native_input_age']
    };
    const countFields=['up_moves','down_moves','coalesced_moves','moves_without_observed_paint',
        'max_raster_pixels_per_paint','max_raster_fraction','paint_samples_with_lane_tint',
        'capture_regions','scene_renders','repeat_scene_renders','requests_without_observed_paint'];
    const summaryFields=['count','max_ms','over_16_67_ms','p50_ms','p95_ms','p99_ms'];
    const pages=new Set(['','media','cut','edit','fusion','color','fairlight','deliver','photo']);
    function includeTiming(record,event) {
        const names=timingEvents[record.event];
        if(!Array.isArray(names))return;
        for(const name of names) {
            const value=event[name];
            if(!value || typeof value!=='object')continue;
            const result={};
            for(const key of summaryFields)if(Number.isFinite(value[key]))result[key]=value[key];
            if(Object.keys(result).length)record[name]=result;
        }
        for(const key of countFields)if(Number.isFinite(event[key]))record[key]=event[key];
    }

    // Preserve rollback evidence: read old logs without moving or deleting them.
    for(const directory of ['Unbound','OpenGate']) for(const suffix of ['.5','.4','.3','.2','.1','']) {
        const text=read(home+'/Library/Logs/'+directory+'/events.jsonl'+suffix);
        for(const line of text.split('\n')) {
            let event;try{event=JSON.parse(line);}catch(_){continue;}
            const record={};
            for(const key of allowed)if(typeof event[key]==='string'||typeof event[key]==='number'||typeof event[key]==='boolean')record[key]=event[key];
            if(typeof record.event==='string' && record.event.startsWith('lane-color.')) {
                for(const key of ['applied','background','native_rows','sequence'])
                    if(typeof event[key]==='boolean')record[key]=event[key];
                for(const key of ['tracks','swaps','elapsed_ms'])
                    if(Number.isFinite(event[key]))record[key]=event[key];
                if(laneStatuses.has(event.owner_status))record.owner_status=event.owner_status;
            }
            includeTiming(record,event);
            if(record.event==='workspace.page.changed') {
                if(pages.has(event.page))record.page=event.page;
                if(pages.has(event.before))record.before=event.before;
            }
            if(record.event==='input.surface.next-turn' && Number.isFinite(event.elapsed_ms))record.elapsed_ms=event.elapsed_ms;
            // Never carry arbitrary nested widgets, labels, titles, paths or errors.
            if(record.event)records.push(record);
        }
    }
    const installation=[];
    const transactions=argv[2] || '/Library/Application Support/CineWaltz/OpenGate/Transactions';
    const names=ObjC.deepUnwrap($.NSFileManager.defaultManager.contentsOfDirectoryAtPathError(transactions,null)) || [];
    for(const name of names.sort().slice(-30)) {
        // Only installer-generated UUID directories; no arbitrary path traversal.
        if(!/^[A-Fa-f0-9-]{36}$/.test(name))continue;
        const events=[];
        for(const line of read(transactions+'/'+name+'/events.log').split('\n')) {
            const match=line.match(/^(\S+) (preflight|detected|failed|checkpoint|prepared|verifying|installed|rollback|uninstalled)\b/);
            if(match) {
                const record={time:match[1],phase:match[2]};
                for(const field of line.matchAll(/\b(version|build|installed|target|action)=([A-Za-z0-9_.-]+)/g))record[field[1]]=field[2];
                events.push(record);
            }
        }
        if(events.length)installation.push({transaction:name,events:events});
    }
    records.sort((a,b)=>String(a.time||'').localeCompare(String(b.time||'')));
    const resolveInfoPath=argv[3] || '/Applications/DaVinci Resolve/DaVinci Resolve.app/Contents/Info.plist';
    const bundleInfo=ObjC.deepUnwrap($.NSDictionary.dictionaryWithContentsOfFile(resolveInfoPath)) || {};
    const versionValue=value=>typeof value==='string' && /^\d+(?:\.\d+){0,4}(?:[A-Za-z]\d*)?$/.test(value) ? value : null;
    const resolve={version:versionValue(bundleInfo.CFBundleShortVersionString),build:versionValue(bundleInfo.CFBundleVersion)};
    const systemInfoPath=argv[4] || '/System/Library/CoreServices/SystemVersion.plist';
    const systemInfo=ObjC.deepUnwrap($.NSDictionary.dictionaryWithContentsOfFile(systemInfoPath)) || {};
    const system={platform:'macOS',version:versionValue(systemInfo.ProductVersion),
        build:typeof systemInfo.ProductBuildVersion==='string' && /^[A-Za-z0-9.]+$/.test(systemInfo.ProductBuildVersion) ? systemInfo.ProductBuildVersion : null};
    let active_session=null;
    try {
        const state=JSON.parse(read(home+'/Library/Logs/OpenGate/active-session.json'));
        active_session={};
        if(typeof state.session==='string' && /^[A-Fa-f0-9-]{36}$/.test(state.session))active_session.session=state.session;
        if(typeof state.build==='string' && /^[A-Za-z0-9_.-]{1,80}$/.test(state.build))active_session.build=state.build;
        for(const key of ['started','shutdown_at'])
            if(typeof state[key]==='string' && /^\d{4}-\d{2}-\d{2}T[0-9:.]+Z$/.test(state[key]))active_session[key]=state[key];
        if(typeof state.clean_shutdown==='boolean')active_session.clean_shutdown=state.clean_shutdown;
    } catch(_) {}
    const result={schema:1,product:'OpenGate',generated:new Date().toISOString(),raw_logs_included:false,installation:installation,
        system:system,active_session:active_session,environment_observed:'at export time',
        note:'Event fields are allowlisted; project names, paths, widget contents and arbitrary error text are excluded.',
        resolve:resolve,events:records.slice(-10000)};
    const output=$(JSON.stringify(result,null,2)+'\n');
    if(!output.writeToFileAtomicallyEncodingError(destination,true,$.NSUTF8StringEncoding,null))throw Error('Could not save support summary.');
}
