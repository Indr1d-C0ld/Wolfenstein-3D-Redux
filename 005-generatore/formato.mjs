import {resolve} from 'node:path'
import {pathToFileURL} from 'node:url'

export const main = url => process.argv[1] && pathToFileURL(resolve(process.argv[1])).href === url
export function check(ok, message) {
  if (!ok) throw new Error(message)
}
export function range(n,min,max,name) {
  check(Number.isInteger(n) && n>=min && n<=max, name+' fuori intervallo '+min+'…'+max)
}
export function config(c) {
  check(c && c.version===1 && Object.keys(c).every(k=>['version','density','costAmmo'].includes(k)), 'config v1 invalida')
  range(c.density,0,100,'density')
  range(c.costAmmo,1,8,'costAmmo')
}
export function canonical(v) {
  if (Array.isArray(v)) return '['+v.map(canonical).join(',')+']'
  if (v && typeof v==='object') return '{'+Object.keys(v).sort().map(k=>JSON.stringify(k)+':'+canonical(v[k])).join(',')+'}'
  return JSON.stringify(v)
}
