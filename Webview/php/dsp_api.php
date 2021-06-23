<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>Webview</title>
	<style type="text/css">
		input {
			font-size: 11px;
		}
		select {
			font-size: 11px;
		}
	</style>
</head>

<body>
	<div class="row">
	  <div class="col-md-12">
		<table id="t_dac" class="table table-hover .table-responsive table-condensed">

		<?php 
			$yaml = file_get_contents('./dsp_api.yaml');
			$arr = yaml_parse($yaml);

			for ($i=0; $i<count($arr);$i++)
			{
		?>
			<tr>
				<td>
					<span style="font-size: 13px"> 
					<?= "#". ($i+1) . " " . $arr[$i][":cmd"] ?><br>
					</span>
					<?php 
						$cmdword_str = '';
						$cmdword = $arr[$i][":cmdword"];
						for($ii=0; $ii<count($cmdword);$ii++)
						{
							if( ($ii+1) == count($cmdword))
								//$cmdword_str = $cmdword_str . dechex($cmdword[$ii]);
								$cmdword_str = $cmdword_str . ($cmdword[$ii]);
							else
								//$cmdword_str = $cmdword_str . dechex($cmdword[$ii]) . ',';
								$cmdword_str = $cmdword_str . ($cmdword[$ii]) . ',';
						}

						$cmd = $arr[$i][":cmd"];
					?>
					<button class="btn btn-sm btn-success btn-apis" cmd="<?= $cmd ?>" cmdword="<?= $cmdword_str ?>">
						Send
					</button>
				</td>

				<?php
				if(!empty($arr[$i][":params"]))
				{
					$params_count = count($arr[$i][":params"]);
					for($j=0; $j<count($arr[$i][":params"]); $j++)
					{
						$position_str = '';
						$position = $arr[$i][":params"][$j][":position"];
						for($ii=0; $ii<count($position);$ii++)
						{
							if( ($ii+1) == count($position))
								$position_str = $position_str . ($position[$ii]);
							else
								$position_str = $position_str . ($position[$ii]) . ',';
						}

						$params_type = $arr[$i][":params"][$j][":type"];
						$params_multiply_factor = (!empty($arr[$i][":params"][$j][":multiply_factor"])) ? $arr[$i][":params"][$j][":multiply_factor"] : 1;

						if($params_type == 'Hexadecimal')
						{
							$params_title = $arr[$i][":params"][$j][":name"] . " | " . 'Hexadecimal value';
						}
						else
						{
							$params_range = (!empty($arr[$i][":params"][$j][":range"])) ? implode(',', $arr[$i][":params"][$j][":range"]) : '';
							$params_title = $arr[$i][":params"][$j][":name"] . " | " . $params_range;
						}

				?>
					<td> 
						<a style="color:#666;font-size:11px" title="<?=  $params_title;  ?>">
							<?php   
							$param_name = $arr[$i][":params"][$j][":name"]; 
							if(strlen ($param_name) > 18)
								echo substr($arr[$i][":params"][$j][":name"], 0, 18 ) . "...";
							else
								echo $param_name;
							?>		
						</a>
						<br>
						<?php
						if( $arr[$i][":params"][$j][":type"] == "Choice") {
						?>
							<select style="width:110px; height:30px" params_multiply_factor=<?= $params_multiply_factor ?> params_type="<?= $params_type ?>" position="<?= $position_str ?>">
								<?php 
									$choices_arr = $arr[$i][":params"][$j][":choices"];
									for($m=0; $m<count($choices_arr); $m++){
									$vals =  explode('-', $choices_arr[$m]);
									$val = trim($vals[0]);
								?>
								<option value="<?= $val ?>"><?= $choices_arr[$m] ?></option>
								<?php } ?>
							</select>
						<?php } else { ?>
							<input type="text" name="text1" value=0 placeholder="<?= $params_type ?>" params_multiply_factor=<?= $params_multiply_factor ?>  params_type="<?= $params_type ?>" position="<?= $position_str ?>"  style="width:110px; height:30px">
						<?php } ?>

					</td>

				<?php
					}
				}
				?>
			</tr>

		<?php
			}
		 ?>
		</table>

	  </div>
	</div>


	<!-- Modal -->
	<div class="modal fade" id="myModal" tabindex="-1" role="dialog" aria-labelledby="myModalLabel">
	  <div class="modal-dialog modal-lg" role="document">
	    <div class="modal-content">
	      <div class="modal-header">
	        <button type="button" class="close" data-dismiss="modal" aria-label="Close"><span aria-hidden="true">&times;</span></button>
	        <h4 class="modal-title" id="myModalLabel">DSP API Reslut</h4>
	      </div>
	      <div class="modal-body">
	        
	      </div>

	    </div>
	  </div>
	</div>
	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
		var dsp_pop_win = localStorage.getItem('dsp_pop_win');

		$(document).ready(function(){
			$(".btn-apis").click(function(){
				var cmd = $(this).attr('cmd');
				var cmdword = $(this).attr('cmdword');
				var params_str = ''
				var position_str = ''
				var params_type_str = ''
				var params_multiply_factor_str = ''

				//var api_info = window.top.document.getElementById("api_info");

				
				$("#api_info", window.top.document).append("send: " + cmd +" : " + cmdword + "\r\n");

				var parent = $(this).parent().nextAll('td');
				parent.each(function(i){
					//alert($(this).find(':input').val());
					params = $(this).find(':input').val();
					params_str = params_str + params + ',';

					position =  $(this).find(':input').attr('position');
					position_str = position_str + position + '|';

					params_type = $(this).find(':input').attr('params_type');
					params_type_str = params_type_str + params_type + '|';

					params_multiply_factor = $(this).find(':input').attr('params_multiply_factor');
					params_multiply_factor_str = params_multiply_factor_str + params_multiply_factor + '|';


					$("#api_info", window.top.document).append("params#" + i + ": "  + params + ">>>params_type: " + params_type + ">>>position: " + position + "\r\n");
				});

				$("#api_info", window.top.document).append("---------------------------------------------------------------------------\r\n");
				//alert(params_str);

				url = "cgi/cgi_dsp.php?opt=set_api" + "&cmdword=" + cmdword + "&params_str=" + params_str + "&position_str=" + position_str + "&params_type_str=" + params_type_str + "&cmd=" + cmd + "&params_multiply_factor_str=" + params_multiply_factor_str ;
				$.get(url, function(data, status){
					console.log("resp...");
					console.log(data);

					$("#api_info", window.top.document).append("resp:" + data.replace(/\r\n/g, "\r\n")  + "\r\n");

					//Jump to the last line
					var d = window.top.document.getElementById("api_info").scrollHeight;
					window.top.document.getElementById("api_info").scrollTop = d;

					$(".modal-body").html("resp:" + data.replace(/\r\n/g, "<br>")  + "<br>");

					if(dsp_pop_win)
					{
						if(dsp_pop_win == 'enable')
						{
							$('#myModal').modal('show');
						}
					}
					else
					{
						$('#myModal').modal('show');
					}

				});

				
			});

		});


	</script>

</body>
</html>